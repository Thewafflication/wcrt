[CmdletBinding()]
param(
    [Parameter(Mandatory = $true)]
    [string]$Binary,

    [Parameter(Mandatory = $true)]
    [string]$CompiledResource
)

$ErrorActionPreference = 'Stop'
Add-Type -TypeDefinition @'
using System;
using System.IO;
using System.Runtime.InteropServices;

public static class WcrtResourceApi
{
    [DllImport("kernel32.dll", CharSet = CharSet.Unicode, SetLastError = true)]
    public static extern IntPtr BeginUpdateResource(string file, bool deleteExisting);

    [DllImport("kernel32.dll", CharSet = CharSet.Unicode, SetLastError = true)]
    public static extern bool UpdateResource(IntPtr update, IntPtr type,
        IntPtr name, ushort language, byte[] data, uint size);

    [DllImport("kernel32.dll", SetLastError = true)]
    public static extern bool EndUpdateResource(IntPtr update, bool discard);

    private static int SectionTable(byte[] image, int pe)
    {
        return pe + 24 + BitConverter.ToUInt16(image, pe + 20);
    }

    private static int DebugDirectoryEntry(byte[] image, int pe)
    {
        int directories = pe + 24 + (BitConverter.ToUInt16(image, pe + 24) == 0x20b ? 112 : 96);
        return BitConverter.ToUInt32(image, directories - 4) > 6 ? directories + 6 * 8 : 0;
    }

    private static int TranslateRva(byte[] original, int originalPe, byte[] image, int pe,
        int rva, int size, out int oldOffset, out int newOffset)
    {
        int oldSections = SectionTable(original, originalPe);
        int oldCount = BitConverter.ToUInt16(original, originalPe + 6);
        int newSections = SectionTable(image, pe);
        int newCount = BitConverter.ToUInt16(image, pe + 6);
        for (int source = oldSections; source < oldSections + oldCount * 40; source += 40)
        {
            int delta = rva - BitConverter.ToInt32(original, source + 12);
            if (delta < 0 || size > BitConverter.ToInt32(original, source + 16) - delta)
                continue;
            ulong name = BitConverter.ToUInt64(original, source);
            for (int target = newSections; target < newSections + newCount * 40; target += 40)
            {
                if (name != BitConverter.ToUInt64(image, target) ||
                    size > BitConverter.ToInt32(image, target + 16) - delta)
                    continue;
                oldOffset = BitConverter.ToInt32(original, source + 20) + delta;
                newOffset = BitConverter.ToInt32(image, target + 20) + delta;
                return BitConverter.ToInt32(image, target + 12) + delta;
            }
        }
        throw new InvalidDataException("Resource update lost a section referenced by the PE debug directory.");
    }

    private static void RestoreDebugDirectory(byte[] original, int originalPe, byte[] image,
        int pe, int originalEntry)
    {
        int address = BitConverter.ToInt32(original, originalEntry);
        int size = BitConverter.ToInt32(original, originalEntry + 4);
        if (size <= 0 || size % 28 != 0)
            throw new InvalidDataException("Invalid input PE debug directory.");
        int oldOffset;
        int newOffset;
        int newAddress = TranslateRva(original, originalPe, image, pe, address, size,
            out oldOffset, out newOffset);
        int entry = DebugDirectoryEntry(image, pe);
        if (entry == 0)
            throw new InvalidDataException("Resource update removed the PE debug directory entry.");
        Array.Copy(BitConverter.GetBytes(newAddress), 0, image, entry, 4);
        Array.Copy(BitConverter.GetBytes(size), 0, image, entry + 4, 4);
        Array.Copy(original, oldOffset, image, newOffset, size);

        for (int record = newOffset; record < newOffset + size; record += 28)
        {
            int payloadAddress = BitConverter.ToInt32(image, record + 20);
            int payloadSize = BitConverter.ToInt32(image, record + 16);
            if (payloadSize == 0)
                continue;
            int oldPayload;
            int newPayload;
            int newPayloadAddress = TranslateRva(original, originalPe, image, pe, payloadAddress,
                payloadSize, out oldPayload, out newPayload);
            Array.Copy(original, oldPayload, image, newPayload, payloadSize);
            Array.Copy(BitConverter.GetBytes(newPayloadAddress), 0, image, record + 20, 4);
            Array.Copy(BitConverter.GetBytes(newPayload), 0, image, record + 24, 4);
        }
    }

    private static byte[] RestoreCoffSymbols(byte[] original, int originalPe, byte[] image,
        int pe, int symbolTable)
    {
        int symbolCount = checked((int)BitConverter.ToUInt32(original, originalPe + 16));
        int strings = checked(symbolTable + 18 * symbolCount);
        int stringSize = checked((int)BitConverter.ToUInt32(original, strings));
        if (stringSize < 4 || stringSize > original.Length - strings)
            throw new InvalidDataException("Invalid input PE COFF string table.");

        int originalSections = SectionTable(original, originalPe);
        int sections = SectionTable(image, pe);
        int sectionCount = BitConverter.ToUInt16(image, pe + 6);
        for (int index = 0; index < symbolCount;)
        {
            int symbol = symbolTable + 18 * index;
            int section = BitConverter.ToInt16(original, symbol + 12);
            if (section > 0)
            {
                int before = originalSections + 40 * (section - 1);
                int after = sections + 40 * (section - 1);
                if (section > sectionCount ||
                    BitConverter.ToUInt64(original, before) != BitConverter.ToUInt64(image, after) ||
                    BitConverter.ToUInt32(original, before + 12) != BitConverter.ToUInt32(image, after + 12))
                    throw new InvalidDataException("Resource update moved a COFF symbol's section.");
            }
            index += 1 + original[symbol + 17];
        }

        int destination = checked((image.Length + 3) & ~3);
        int tableSize = checked(strings + stringSize - symbolTable);
        Array.Resize(ref image, checked(destination + tableSize));
        Array.Copy(original, symbolTable, image, destination, tableSize);
        Array.Copy(BitConverter.GetBytes(destination), 0, image, pe + 12, 4);
        Array.Copy(BitConverter.GetBytes(symbolCount), 0, image, pe + 16, 4);
        return image;
    }

    // Windows can move debug sections and discard the COFF overlay while
    // retaining their old directory entries. Restore from the pre-update PE.
    public static void RestorePeMetadata(byte[] original, string path)
    {
        int originalPe = BitConverter.ToInt32(original, 0x3c);
        int symbols = checked((int)BitConverter.ToUInt32(original, originalPe + 12));
        int originalEntry = DebugDirectoryEntry(original, originalPe);
        bool hasDebug = originalEntry != 0 && BitConverter.ToInt32(original, originalEntry) != 0;
        if (symbols == 0 && !hasDebug)
            return;
        byte[] image = File.ReadAllBytes(path);
        int pe = BitConverter.ToInt32(image, 0x3c);
        if (hasDebug)
            RestoreDebugDirectory(original, originalPe, image, pe, originalEntry);
        if (symbols != 0)
            image = RestoreCoffSymbols(original, originalPe, image, pe, symbols);
        int checksum = pe + 24 + 64;
        Array.Clear(image, checksum, 4);
        uint sum = 0;
        for (int offset = 0; offset < image.Length; offset += 2)
        {
            sum += image[offset];
            if (offset + 1 < image.Length)
                sum += (uint)image[offset + 1] << 8;
            sum = (sum & 0xffff) + (sum >> 16);
        }
        sum = ((sum & 0xffff) + (sum >> 16)) + (uint)image.Length;
        Array.Copy(BitConverter.GetBytes(sum), 0, image, checksum, 4);
        File.WriteAllBytes(path, image);
    }
}
'@

function Read-ResourceIdentifier {
    param([IO.BinaryReader]$Reader)
    $first = $Reader.ReadUInt16()
    if ($first -eq 0xffff) {
        return [PSCustomObject]@{ Ordinal = $Reader.ReadUInt16(); Text = $null }
    }
    $characters = [Collections.Generic.List[char]]::new()
    while ($first -ne 0) {
        $characters.Add([char]$first)
        $first = $Reader.ReadUInt16()
    }
    [PSCustomObject]@{ Ordinal = $null; Text = -join $characters }
}

function Get-IdentifierPointer {
    param($Identifier)
    if ($null -ne $Identifier.Ordinal) {
        return [PSCustomObject]@{ Pointer = [IntPtr]$Identifier.Ordinal; Allocated = $false }
    }
    [PSCustomObject]@{
        Pointer = [Runtime.InteropServices.Marshal]::StringToHGlobalUni($Identifier.Text)
        Allocated = $true
    }
}

$binaryPath = (Resolve-Path -LiteralPath $Binary).Path
$originalBinary = [IO.File]::ReadAllBytes($binaryPath)
$resourcePath = (Resolve-Path -LiteralPath $CompiledResource).Path
$stream = [IO.File]::OpenRead($resourcePath)
$reader = [IO.BinaryReader]::new($stream)
$records = [Collections.Generic.List[object]]::new()
try {
    while ($stream.Position -lt $stream.Length) {
        while (($stream.Position % 4) -ne 0) { $null = $reader.ReadByte() }
        if ($stream.Position -ge $stream.Length) { break }
        $recordStart = $stream.Position
        $dataSize = $reader.ReadUInt32()
        $headerSize = $reader.ReadUInt32()
        $type = Read-ResourceIdentifier $reader
        $name = Read-ResourceIdentifier $reader
        $stream.Position = $recordStart + $headerSize - 10
        $language = $reader.ReadUInt16()
        $stream.Position = $recordStart + $headerSize
        $data = $reader.ReadBytes($dataSize)
        if ($dataSize -gt 0) {
            $records.Add([PSCustomObject]@{
                Type = $type; Name = $name; Language = $language; Data = $data
            })
        }
    }
} finally {
    $reader.Dispose()
    $stream.Dispose()
}

$handle = [WcrtResourceApi]::BeginUpdateResource($binaryPath, $false)
if ($handle -eq [IntPtr]::Zero) {
    throw "BeginUpdateResource failed: $([Runtime.InteropServices.Marshal]::GetLastWin32Error())"
}
$success = $false
try {
    foreach ($record in $records) {
        $typePointer = Get-IdentifierPointer $record.Type
        $namePointer = Get-IdentifierPointer $record.Name
        try {
            if (-not [WcrtResourceApi]::UpdateResource($handle,
                $typePointer.Pointer, $namePointer.Pointer, $record.Language,
                $record.Data, $record.Data.Length)) {
                throw "UpdateResource failed: $([Runtime.InteropServices.Marshal]::GetLastWin32Error())"
            }
        } finally {
            if ($typePointer.Allocated) {
                [Runtime.InteropServices.Marshal]::FreeHGlobal($typePointer.Pointer)
            }
            if ($namePointer.Allocated) {
                [Runtime.InteropServices.Marshal]::FreeHGlobal($namePointer.Pointer)
            }
        }
    }
    $success = $true
} finally {
    if (-not [WcrtResourceApi]::EndUpdateResource($handle, -not $success)) {
        throw "EndUpdateResource failed: $([Runtime.InteropServices.Marshal]::GetLastWin32Error())"
    }
}
[WcrtResourceApi]::RestorePeMetadata($originalBinary, $binaryPath)
