/**
 * @file stdio_format.c
 * @brief Implements C89 and C99 narrow formatted output.
 */

#include <inttypes.h>
#include <limits.h>
#include <stdarg.h>
#include <stddef.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#include "internal/file.h"
#include "internal/ms_stdio.h"

/** @brief Parsed length modifiers used by the formatting engine. */
enum wcrt_format_length {
    WCRT_LENGTH_NONE,
    WCRT_LENGTH_HH,
    WCRT_LENGTH_H,
    WCRT_LENGTH_L,
    WCRT_LENGTH_LL,
    WCRT_LENGTH_J,
    WCRT_LENGTH_Z,
    WCRT_LENGTH_T,
    WCRT_LENGTH_CAPITAL_L
};

/** @brief Destination state shared by all formatted-output contracts. */
struct wcrt_output {
    FILE *stream;
    char *string;
    size_t count;
    size_t limit;
    int bounded;
    int failed;
    const struct wcrt_ms_format *ms;
    int overflow;
    int invalid;
};

/** @brief Binary64 representation used for exact classification. */
union wcrt_format_double {
    unsigned long long bits;
    double value;
};

static const char *wcrt_special_number(unsigned long long magnitude,
    int negative, int upper, const struct wcrt_ms_format *ms)
{
    const unsigned long long quiet_bit = 1ULL << 51;
    unsigned long long fraction = magnitude & 0xfffffffffffffULL;
    if (ms != NULL && (ms->flags & WCRT_PRINTF_LEGACY_MS)) {
        if (fraction == 0) return "1#INF";
        if (negative && fraction == quiet_bit) return "1#IND";
        return (fraction & quiet_bit) ? "1#QNAN" : "1#SNAN";
    }
    if (fraction == 0) return upper ? "INF" : "inf";
    if (ms != NULL) {
        if (negative && fraction == quiet_bit)
            return upper ? "NAN(IND)" : "nan(ind)";
        if (!(fraction & quiet_bit)) return upper ? "NAN(SNAN)" : "nan(snan)";
    }
    return upper ? "NAN" : "nan";
}

/** @brief Emits one logical formatter byte without crossing a bound. */
static void wcrt_emit(struct wcrt_output *output, int character)
{
    if (output->failed) return;
    if (output->stream != NULL) {
        if (fputc(character, output->stream) == EOF) output->failed = 1;
    } else if (!output->bounded || output->count < output->limit) {
        if (output->string == NULL) output->failed = 1;
        else output->string[output->count] = (char)character;
    } else if (output->ms != NULL && output->string != NULL &&
        !(output->ms->flags & WCRT_PRINTF_STANDARD_COUNT)) {
        output->overflow = 1;
        output->failed = 1;
        return;
    }
    if (output->count == (size_t)INT_MAX) output->failed = 1;
    else ++output->count;
}

/** @brief Emits repeated padding bytes. */
static void wcrt_padding(struct wcrt_output *output, int character,
    int count)
{
    while (count-- > 0 && !output->failed) wcrt_emit(output, character);
}

/** @brief Emits a field, preserving a sign or radix prefix before zeroes. */
static void wcrt_field(struct wcrt_output *output, const char *text,
    int length, int width, int left, int zero)
{
    int padding = width > length ? width - length : 0;
    int prefix = 0;
    if (!left && zero && length > 0 &&
        (text[0] == '+' || text[0] == '-' || text[0] == ' ')) {
        prefix = 1;
    }
    if (!left && zero && length > prefix + 1 && text[prefix] == '0' &&
        (text[prefix + 1] == 'x' || text[prefix + 1] == 'X')) {
        prefix += 2;
    }
    if (!left && zero) {
        while (prefix-- > 0) {
            wcrt_emit(output, *text++);
            --length;
        }
    }
    if (!left) wcrt_padding(output, zero ? '0' : ' ', padding);
    while (length-- > 0 && !output->failed) wcrt_emit(output, *text++);
    if (left) wcrt_padding(output, ' ', padding);
}

/** @brief Converts an unsigned integer into forward radix digits. */
static int wcrt_unsigned(char *result, unsigned long long value, int base,
    int upper)
{
    const char *digits = upper ? "0123456789ABCDEF" :
        "0123456789abcdef";
    char reversed[65];
    int count = 0;
    int index;
    do {
        reversed[count++] = digits[value % (unsigned int)base];
        value /= (unsigned int)base;
    } while (value != 0);
    for (index = 0; index < count; ++index) {
        result[index] = reversed[count - index - 1];
    }
    result[count] = '\0';
    return count;
}

/** @brief Appends a signed decimal exponent with at least two digits. */
static int wcrt_exponent(
    char *result, int exponent, int upper, int minimum_digits)
{
    char digits[16];
    int count;
    int length = 0;
    result[length++] = upper ? 'E' : 'e';
    result[length++] = exponent < 0 ? '-' : '+';
    if (exponent < 0) exponent = -exponent;
    count = wcrt_unsigned(digits, (unsigned int)exponent, 10, 0);
    while (length - 2 + count < minimum_digits) result[length++] = '0';
    memcpy(result + length, digits, (size_t)count);
    return length + count;
}

/* An exact binary64 coefficient needs at most 767 decimal digits. */
#define WCRT_DECIMAL_WORDS 86
#define WCRT_DECIMAL_BASE 1000000000UL

struct wcrt_decimal {
    char digits[WCRT_DECIMAL_WORDS * 9];
    int count;
    int exponent;
};

/** @brief Computes the exact decimal coefficient of a finite binary64. */
static void wcrt_decimal_expand(struct wcrt_decimal *decimal,
    unsigned long long magnitude)
{
    unsigned long words[WCRT_DECIMAL_WORDS];
    unsigned long long significand = magnitude & 0xfffffffffffffULL;
    int field = (int)(magnitude >> 52);
    int binary_exponent = field == 0 ? -1074 : field - 1075;
    int scale;
    int power;
    int word_count = 0;
    unsigned long factor;
    unsigned long base;
    int index;

    if (magnitude == 0) {
        decimal->digits[0] = '0';
        decimal->count = 1;
        decimal->exponent = 0;
        return;
    }
    if (field != 0) significand |= 1ULL << 52;
    /* Remove matching powers of two before multiplying by powers of five. */
    while (binary_exponent < 0 && (significand & 1ULL) == 0) {
        significand >>= 1;
        ++binary_exponent;
    }
    do {
        words[word_count++] = (unsigned long)(significand % WCRT_DECIMAL_BASE);
        significand /= WCRT_DECIMAL_BASE;
    } while (significand != 0);

    scale = binary_exponent < 0 ? -binary_exponent : 0;
    power = scale != 0 ? scale : binary_exponent;
    base = scale != 0 ? 5 : 2;
    while (power > 0) {
        unsigned long long carry = 0;
        factor = 1;
        while (power > 0 && factor <= (WCRT_DECIMAL_BASE - 1) / base) {
            factor *= base;
            --power;
        }
        for (index = 0; index < word_count; ++index) {
            unsigned long long product =
                (unsigned long long)words[index] * factor + carry;
            words[index] = (unsigned long)(product % WCRT_DECIMAL_BASE);
            carry = product / WCRT_DECIMAL_BASE;
        }
        if (carry != 0) words[word_count++] = (unsigned long)carry;
    }

    decimal->count = wcrt_unsigned(decimal->digits, words[--word_count], 10, 0);
    while (word_count > 0) {
        unsigned long word = words[--word_count];
        for (index = decimal->count + 8; index >= decimal->count; --index) {
            decimal->digits[index] = (char)('0' + word % 10);
            word /= 10;
        }
        decimal->count += 9;
    }
    decimal->exponent = decimal->count - scale - 1;
}

/** @brief Rounds an exact decimal coefficient at the requested digit. */
static void wcrt_decimal_round(struct wcrt_decimal *decimal, int keep,
    enum wcrt_format_rounding rounding)
{
    int index;
    int round_up = 0;
    if (keep >= decimal->count) return;
    if (rounding == WCRT_FORMAT_UPWARD && keep >= 0) {
        index = keep;
        while (index < decimal->count && decimal->digits[index] == '0') ++index;
        round_up = index < decimal->count;
    } else if (keep >= 0 && (rounding == WCRT_FORMAT_HALF_EVEN ||
        rounding == WCRT_FORMAT_HALF_UP)) {
        round_up = decimal->digits[keep] > '5';
        if (decimal->digits[keep] == '5') {
            index = keep + 1;
            while (index < decimal->count && decimal->digits[index] == '0')
                ++index;
            round_up = rounding == WCRT_FORMAT_HALF_UP ||
                       index < decimal->count ||
                       (keep > 0 && ((decimal->digits[keep - 1] - '0') & 1));
        }
    }
    if (keep <= 0) {
        decimal->digits[0] = round_up ? '1' : '0';
        decimal->count = 1;
        decimal->exponent = round_up ? decimal->exponent - keep + 1 : 0;
        return;
    }
    decimal->count = keep;
    if (!round_up) return;
    index = keep - 1;
    while (index >= 0 && decimal->digits[index] == '9') {
        decimal->digits[index--] = '0';
    }
    if (index >= 0) {
        ++decimal->digits[index];
    } else {
        decimal->digits[0] = '1';
        ++decimal->exponent;
    }
}

/** @brief Supplies an explicit or zero-filled digit at the specified power. */
static char wcrt_decimal_at(const struct wcrt_decimal *decimal, int power)
{
    int index = decimal->exponent - power;
    return index >= 0 && index < decimal->count ? decimal->digits[index] : '0';
}

/** @brief Emits rounded fixed or scientific decimal text. */
static int wcrt_decimal_write(char *result, const struct wcrt_decimal *decimal,
    int precision, int alternate, int upper, int trim, int scientific,
    int exponent_digits)
{
    int power;
    int first = decimal->exponent;
    int last = scientific ? first : 0;
    int position = 0;
    int decimal_position;

    if (first < last) first = last;
    for (power = first; power >= last; --power) {
        result[position++] = wcrt_decimal_at(decimal, power);
    }
    decimal_position = position;
    if (precision > 0 || alternate) result[position++] = '.';
    for (power = last - 1; power >= last - precision; --power) {
        result[position++] = wcrt_decimal_at(decimal, power);
    }
    if (trim && !alternate && position > decimal_position) {
        while (position > decimal_position + 1 && result[position - 1] == '0')
            --position;
        if (position == decimal_position + 1) --position;
    }
    if (scientific) {
        position += wcrt_exponent(
            result + position, decimal->exponent, upper, exponent_digits);
    }
    result[position] = '\0';
    return position;
}

/** @brief Formats finite or special decimal floating output. */
static int wcrt_decimal_float(char *result, unsigned long long magnitude,
    int precision, int alternate, int upper, char conversion,
    enum wcrt_format_rounding rounding, int negative,
    const struct wcrt_ms_format *ms)
{
    struct wcrt_decimal decimal;
    int trim = conversion == 'g' || conversion == 'G';
    int scientific = conversion == 'e' || conversion == 'E';
    int exponent_digits = ms != NULL &&
        (ms->flags & WCRT_PRINTF_THREE_DIGIT_EXPONENT) ? 3 : 2;
    if ((magnitude & 0x7ff0000000000000ULL) == 0x7ff0000000000000ULL) {
        const char *word = wcrt_special_number(magnitude, negative, upper, ms);
        if (ms == NULL || !(ms->flags & WCRT_PRINTF_LEGACY_MS)) {
            strcpy(result, word);
            return (int)strlen(word);
        }
        strcpy(decimal.digits, word);
        decimal.count = (int)strlen(word);
        decimal.exponent = 0;
    } else {
        wcrt_decimal_expand(&decimal, magnitude);
    }
    if (precision < 0) precision = 6;
    if (trim) {
        if (precision == 0) precision = 1;
        wcrt_decimal_round(&decimal, precision, rounding);
        scientific = decimal.exponent < -4 || decimal.exponent >= precision;
        precision -= scientific ? 1 : decimal.exponent + 1;
    } else {
        wcrt_decimal_round(&decimal,
            precision + (scientific ? 0 : decimal.exponent) + 1, rounding);
    }
    return wcrt_decimal_write(result, &decimal, precision, alternate, upper,
        trim, scientific, exponent_digits);
}

/** @brief Formats exact hexadecimal floating output. */
static int wcrt_hexadecimal_float(char *result, double value, int precision,
    int alternate, int upper, enum wcrt_format_rounding rounding, int negative,
    const struct wcrt_ms_format *ms)
{
    const char *hex = upper ? "0123456789ABCDEF" : "0123456789abcdef";
    union wcrt_format_double represented;
    unsigned long long magnitude;
    unsigned long long significand;
    unsigned int exponent_field;
    int exponent;
    int digits;
    int requested = precision;
    int position = 0;
    int index;

    represented.value = value;
    magnitude = represented.bits & 0x7fffffffffffffffULL;
    if (ms != NULL && requested < 0) requested = 13;
    if ((magnitude & 0x7ff0000000000000ULL) == 0x7ff0000000000000ULL) {
        if (ms != NULL && (ms->flags & WCRT_PRINTF_LEGACY_MS)) {
            char *exponent_marker;
            result[0] = '0';
            result[1] = upper ? 'X' : 'x';
            wcrt_decimal_float(result + 2, magnitude, requested, alternate, 0,
                'e', rounding, negative, ms);
            exponent_marker = strrchr(result + 2, 'e');
            *exponent_marker = upper ? 'P' : 'p';
            exponent_marker[3] = '\0';
            return (int)(exponent_marker + 3 - result);
        } else {
            const char *word =
                wcrt_special_number(magnitude, negative, upper, ms);
            strcpy(result, word);
            return (int)strlen(word);
        }
    }
    exponent_field = (unsigned int)(magnitude >> 52);
    significand = magnitude & 0xfffffffffffffULL;
    exponent = exponent_field == 0 ? -1022 : (int)exponent_field - 1023;
    if (exponent_field != 0) significand |= 1ULL << 52;
    if (magnitude == 0) exponent = 0;

    if (requested < 0) {
        digits = 13;
        while (digits > 0 &&
            ((significand >> (52 - digits * 4)) & 15ULL) == 0) {
            --digits;
        }
    } else {
        digits = requested;
        if (digits < 13) {
            int shift = 52 - digits * 4;
            unsigned long long discarded = significand &
                ((1ULL << shift) - 1ULL);
            unsigned long long halfway = 1ULL << (shift - 1);
            unsigned long long retained = significand >> shift;
            if ((rounding == WCRT_FORMAT_UPWARD && discarded != 0) ||
                (rounding == WCRT_FORMAT_HALF_UP && discarded >= halfway) ||
                (rounding == WCRT_FORMAT_HALF_EVEN && (discarded > halfway ||
                    (discarded == halfway && (retained & 1ULL) != 0)))) {
                ++retained;
            }
            significand = retained << shift;
            if (ms == NULL && significand == (1ULL << 53)) {
                significand >>= 1;
                ++exponent;
            }
        }
    }

    result[position++] = '0';
    result[position++] = upper ? 'X' : 'x';
    result[position++] = hex[(significand >> 52) & 15ULL];
    if (digits > 0 || alternate) result[position++] = '.';
    for (index = 0; index < digits; ++index) {
        unsigned int digit = index < 13 ?
            (unsigned int)((significand >> (48 - index * 4)) & 15ULL) :
            0U;
        result[position++] = hex[digit];
    }
    result[position++] = upper ? 'P' : 'p';
    result[position++] = exponent < 0 ? '-' : '+';
    if (exponent < 0) exponent = -exponent;
    position += wcrt_unsigned(result + position,
        (unsigned int)exponent, 10, 0);
    return position;
}

/** @brief Returns a signed argument using its exact promoted type. */
static long long wcrt_signed_argument(va_list *arguments,
    enum wcrt_format_length length)
{
    if (length == WCRT_LENGTH_L) return va_arg(*arguments, long);
    if (length == WCRT_LENGTH_LL || length == WCRT_LENGTH_J) {
        return va_arg(*arguments, long long);
    }
    if (length == WCRT_LENGTH_Z || length == WCRT_LENGTH_T) {
        return va_arg(*arguments, ptrdiff_t);
    }
    if (length == WCRT_LENGTH_HH) {
        return (signed char)va_arg(*arguments, int);
    }
    if (length == WCRT_LENGTH_H) return (short)va_arg(*arguments, int);
    return va_arg(*arguments, int);
}

/** @brief Returns an unsigned argument using its exact promoted type. */
static unsigned long long wcrt_unsigned_argument(va_list *arguments,
    enum wcrt_format_length length)
{
    if (length == WCRT_LENGTH_L) return va_arg(*arguments, unsigned long);
    if (length == WCRT_LENGTH_LL || length == WCRT_LENGTH_J) {
        return va_arg(*arguments, unsigned long long);
    }
    if (length == WCRT_LENGTH_Z || length == WCRT_LENGTH_T) {
        return va_arg(*arguments, size_t);
    }
    if (length == WCRT_LENGTH_HH) {
        return (unsigned char)va_arg(*arguments, int);
    }
    if (length == WCRT_LENGTH_H) {
        return (unsigned short)va_arg(*arguments, int);
    }
    return va_arg(*arguments, unsigned int);
}

/** @brief Stores the logical output count for a percent-n directive. */
static void wcrt_store_count(va_list *arguments,
    enum wcrt_format_length length, size_t count)
{
    if (length == WCRT_LENGTH_HH) {
        *va_arg(*arguments, signed char *) = (signed char)count;
    } else if (length == WCRT_LENGTH_H) {
        *va_arg(*arguments, short *) = (short)count;
    } else if (length == WCRT_LENGTH_L) {
        *va_arg(*arguments, long *) = (long)count;
    } else if (length == WCRT_LENGTH_LL) {
        *va_arg(*arguments, long long *) = (long long)count;
    } else if (length == WCRT_LENGTH_J) {
        *va_arg(*arguments, intmax_t *) = (intmax_t)count;
    } else if (length == WCRT_LENGTH_Z || length == WCRT_LENGTH_T) {
        *va_arg(*arguments, ptrdiff_t *) = (ptrdiff_t)count;
    } else {
        *va_arg(*arguments, int *) = (int)count;
    }
}

/** @brief Parses a decimal width or precision with checked saturation. */
static int wcrt_format_number(const char **format)
{
    int result = 0;
    while (**format >= '0' && **format <= '9') {
        int digit = *(*format)++ - '0';
        if (result > (INT_MAX - digit) / 10) result = INT_MAX;
        else result = result * 10 + digit;
    }
    return result;
}

static void wcrt_emit_ms_counted_string(struct wcrt_output *output,
    const struct wcrt_ms_counted_string *value, int wide, int width, int left)
{
    if (value == NULL || value->buffer == NULL) {
        wcrt_field(output, "(null)", 6, width, left, 0);
    } else if (!wide) {
        wcrt_field(output, value->buffer, value->length, width, left, 0);
    } else {
        const wchar_t *text = value->buffer;
        int length = value->length / sizeof(*text);
        int padding = width > length ? width - length : 0;
        int index;
        for (index = 0; index < length; ++index) {
            if ((unsigned int)text[index] > 0xffU) {
                errno = EILSEQ;
                output->failed = 1;
                return;
            }
        }
        if (!left) wcrt_padding(output, ' ', padding);
        for (index = 0; index < length && !output->failed; ++index) {
            wcrt_emit(output, (unsigned char)text[index]);
        }
        if (left) wcrt_padding(output, ' ', padding);
    }
}

/** @brief Implements the shared formatted-output directive parser. */
static int wcrt_format(struct wcrt_output *output, const char *format,
    va_list arguments)
{
    const struct wcrt_ms_format *ms = output->ms;
    while (*format != '\0' && !output->failed) {
        int left = 0, plus = 0, space = 0, alternate = 0, zero = 0;
        int width = 0, precision = -1;
        enum wcrt_format_length length = WCRT_LENGTH_NONE;
        char conversion;
        char value[96];
        char *field_value = value;
        char *allocated = NULL;
        int value_length = 0;

        if (*format != '%') {
            wcrt_emit(output, *format++);
            continue;
        }
        ++format;
        for (;;) {
            if (*format == '-') left = 1;
            else if (*format == '+') plus = 1;
            else if (*format == ' ') space = 1;
            else if (*format == '#') alternate = 1;
            else if (*format == '0') zero = 1;
            else break;
            ++format;
        }
        if (*format == '*') {
            width = va_arg(arguments, int);
            if (width < 0) {
                left = 1;
                width = width == INT_MIN ? INT_MAX : -width;
            }
            ++format;
        } else {
            width = wcrt_format_number(&format);
        }
        if (*format == '.') {
            ++format;
            if (*format == '*') {
                precision = va_arg(arguments, int);
                if (precision < 0) precision = -1;
                ++format;
            } else {
                precision = wcrt_format_number(&format);
            }
        }
        if (ms != NULL && (ms->flags & WCRT_PRINTF_LEGACY_MS)) {
            while (*format == 'F' || *format == 'N') ++format;
        }
        if (ms != NULL && *format == 'N') {
            output->invalid = 1;
            return -1;
        }
        if (format[0] == 'h' && format[1] == 'h') {
            length = WCRT_LENGTH_HH;
            format += 2;
        } else if (*format == 'h') {
            length = WCRT_LENGTH_H;
            ++format;
        } else if (format[0] == 'l' && format[1] == 'l') {
            length = WCRT_LENGTH_LL;
            format += 2;
        } else if (*format == 'l') {
            length = WCRT_LENGTH_L;
            ++format;
        } else if (format[0] == 'I' && format[1] == '6' &&
            format[2] == '4') {
            length = WCRT_LENGTH_LL;
            format += 3;
        } else if (ms != NULL && format[0] == 'I') {
            if (format[1] == '3' && format[2] == '2') {
                format += 3;
            } else {
                length = WCRT_LENGTH_Z;
                ++format;
            }
        } else if (ms != NULL && *format == 'w') {
            length = WCRT_LENGTH_L;
            ++format;
        } else if (ms != NULL && *format == 'T') {
            length = WCRT_LENGTH_H;
            ++format;
        } else if (*format == 'j') {
            length = WCRT_LENGTH_J;
            ++format;
        } else if (*format == 'z') {
            length = WCRT_LENGTH_Z;
            ++format;
        } else if (*format == 't') {
            length = WCRT_LENGTH_T;
            ++format;
        } else if (*format == 'L') {
            length = WCRT_LENGTH_CAPITAL_L;
            ++format;
        }
        conversion = *format;
        if (conversion == '\0') {
            if (ms == NULL) return -1;
            if (ms->secure) {
                output->invalid = 1;
                return -1;
            }
            break;
        }
        ++format;
        if (ms != NULL && (conversion == 'S' || conversion == 'C')) {
            conversion = conversion == 'S' ? 's' : 'c';
            if (length == WCRT_LENGTH_NONE) length = WCRT_LENGTH_L;
        }

        if ((conversion == 'd' || conversion == 'i' ||
            conversion == 'u' || conversion == 'o' ||
            conversion == 'x' || conversion == 'X' ||
            conversion == 'p') && precision > 64) {
            if (precision > INT_MAX - 70) return -1;
            allocated = (char *)malloc((size_t)precision + 70U);
            if (allocated == NULL) return -1;
            field_value = allocated;
        }

        if (conversion == 'd' || conversion == 'i') {
            long long signed_value = wcrt_signed_argument(&arguments, length);
            unsigned long long magnitude;
            char sign = 0;
            char digits[65];
            int digit_count;
            if (signed_value < 0) {
                sign = '-';
                magnitude = 0ULL - (unsigned long long)signed_value;
            } else {
                sign = plus ? '+' : (space ? ' ' : 0);
                magnitude = (unsigned long long)signed_value;
            }
            digit_count = magnitude == 0 && precision == 0 ? 0 :
                wcrt_unsigned(digits, magnitude, 10, 0);
            if (sign != 0) field_value[value_length++] = sign;
            while (precision > digit_count) {
                field_value[value_length++] = '0';
                --precision;
            }
            memcpy(field_value + value_length, digits, (size_t)digit_count);
            value_length += digit_count;
            if (precision >= 0) zero = 0;
        } else if (conversion == 'u' || conversion == 'o' ||
            conversion == 'x' || conversion == 'X' || conversion == 'p') {
            unsigned long long number;
            char digits[65];
            int base = conversion == 'o' ? 8 :
                (conversion == 'u' ? 10 : 16);
            int digit_count;
            int ms_pointer = conversion == 'p' && ms != NULL;
            if (conversion == 'p') {
                number = (unsigned long long)(size_t)
                    va_arg(arguments, void *);
                if (ms_pointer) precision = (int)(2 * sizeof(void *));
            } else {
                number = wcrt_unsigned_argument(&arguments, length);
            }
            digit_count = number == 0 && precision == 0
                              ? 0
                              : wcrt_unsigned(digits, number, base,
                                    conversion == 'X' || ms_pointer);
            if (!ms_pointer &&
                (conversion == 'p' || (alternate && number != 0)) &&
                base == 16) {
                field_value[value_length++] = '0';
                field_value[value_length++] = conversion == 'X' ? 'X' : 'x';
            }
            if (alternate && base == 8 &&
                (digit_count == 0 || digits[0] != '0')) {
                field_value[value_length++] = '0';
            }
            while (precision > digit_count) {
                field_value[value_length++] = '0';
                --precision;
            }
            memcpy(field_value + value_length, digits,
                (size_t)digit_count);
            value_length += digit_count;
            if (precision >= 0) zero = 0;
        } else if (conversion == 'c') {
            wint_t character = length == WCRT_LENGTH_L ?
                va_arg(arguments, wint_t) : (wint_t)va_arg(arguments, int);
            if (length == WCRT_LENGTH_L && character > 0xffU) {
                errno = EILSEQ;
                output->failed = 1;
            } else {
                value[0] = (char)(unsigned char)character;
                value_length = 1;
            }
        } else if (ms != NULL && conversion == 'Z') {
            const struct wcrt_ms_counted_string *counted =
                va_arg(arguments, const struct wcrt_ms_counted_string *);
            wcrt_emit_ms_counted_string(
                output, counted, length != WCRT_LENGTH_H, width, left);
            continue;
        } else if (conversion == 's') {
            if (length == WCRT_LENGTH_L) {
                const wchar_t *wide = va_arg(arguments, const wchar_t *);
                int wide_length = 0;
                if (wide == NULL) {
                    wcrt_field(output, "(null)", 6, width, left, 0);
                    continue;
                }
                while ((precision < 0 || wide_length < precision) &&
                    wide[wide_length] != 0) {
                    if ((unsigned int)wide[wide_length] > 0xffU) {
                        errno = EILSEQ;
                        output->failed = 1;
                        break;
                    }
                    ++wide_length;
                }
                if (!output->failed) {
                    int padding = width > wide_length ?
                        width - wide_length : 0;
                    int index;
                    if (!left) wcrt_padding(output, ' ', padding);
                    for (index = 0; index < wide_length; ++index) {
                        wcrt_emit(output, (char)wide[index]);
                    }
                    if (left) wcrt_padding(output, ' ', padding);
                }
                continue;
            } else {
                const char *string = va_arg(arguments, const char *);
                size_t string_length;
                if (string == NULL) string = "(null)";
                if (precision < 0) string_length = strlen(string);
                else {
                    string_length = 0;
                    while (string_length < (size_t)precision &&
                           string[string_length] != '\0') {
                        ++string_length;
                    }
                }
                if (string_length > (size_t)INT_MAX) return -1;
                value_length = (int)string_length;
                wcrt_field(output, string, value_length, width, left, 0);
                continue;
            }
        } else if (conversion == 'f' || conversion == 'F' ||
            conversion == 'e' || conversion == 'E' ||
            conversion == 'g' || conversion == 'G' ||
            conversion == 'a' || conversion == 'A') {
            union wcrt_format_double represented;
            double number = length == WCRT_LENGTH_CAPITAL_L ?
                (double)va_arg(arguments, long double) :
                va_arg(arguments, double);
            unsigned long long magnitude;
            int upper = conversion == 'F' || conversion == 'E' ||
                conversion == 'G' || conversion == 'A';
            enum wcrt_format_rounding rounding =
                ms == NULL ? WCRT_FORMAT_HALF_EVEN : ms->rounding;
            int negative;
            size_t capacity;
            represented.value = number;
            negative = (represented.bits >> 63) != 0;
            magnitude = represented.bits & 0x7fffffffffffffffULL;
            if (precision > INT_MAX - 400) return -1;
            capacity = (size_t)(precision < 0 ? 16 : precision) + 400U;
            allocated = (char *)malloc(capacity);
            if (allocated == NULL) return -1;
            if (negative) {
                allocated[value_length++] = '-';
            } else if (plus) {
                allocated[value_length++] = '+';
            } else if (space) {
                allocated[value_length++] = ' ';
            }
            represented.bits = magnitude;
            number = represented.value;
            if ((magnitude & 0x7ff0000000000000ULL) ==
                0x7ff0000000000000ULL) {
                zero = 0;
            }
            if (rounding == WCRT_FORMAT_DOWNWARD ||
                rounding == WCRT_FORMAT_UPWARD) {
                int away_from_zero = rounding == (negative ?
                    WCRT_FORMAT_DOWNWARD : WCRT_FORMAT_UPWARD);
                rounding = away_from_zero ? WCRT_FORMAT_UPWARD
                                          : WCRT_FORMAT_TOWARD_ZERO;
            }
            if (conversion == 'a' || conversion == 'A') {
                value_length += wcrt_hexadecimal_float(
                    allocated + value_length, number, precision,
                    alternate, upper, rounding, negative, ms);
            } else {
                value_length += wcrt_decimal_float(
                    allocated + value_length, magnitude, precision,
                    alternate, upper, conversion, rounding, negative, ms);
            }
            wcrt_field(output, allocated, value_length, width, left, zero);
            free(allocated);
            continue;
        } else if (conversion == 'n') {
            if (ms != NULL && (ms->secure || !ms->count_enabled)) {
                output->invalid = 1;
                return -1;
            }
            wcrt_store_count(&arguments, length, output->count);
            continue;
        } else if (conversion == '%') {
            value[0] = '%';
            value_length = 1;
        } else if (ms != NULL && !ms->secure) {
            value[0] = conversion;
            value_length = 1;
        } else {
            if (ms != NULL) output->invalid = 1;
            return -1;
        }
        wcrt_field(output, field_value, value_length, width, left,
            zero && !left);
        if (allocated != NULL) free(allocated);
    }
    if (output->string != NULL && !output->bounded && !output->failed) {
        output->string[output->count] = '\0';
    }
    return output->failed ? -1 : (int)output->count;
}

int __wcrt_vformat_ms_narrow(struct wcrt_ms_format_output *destination,
    const struct wcrt_ms_format *options, const char *format, va_list arguments)
{
    struct wcrt_output output = {0};
    int result;
    output.stream = destination->stream;
    output.string = destination->buffer;
    output.limit = destination->capacity;
    output.bounded = 1;
    output.ms = options;
    if (output.stream != NULL && __wcrt_lock_stream(output.stream) != 0)
        return -1;
    result = wcrt_format(&output, format, arguments);
    if (output.stream != NULL) __wcrt_unlock_stream(output.stream);
    destination->used =
        output.count < output.limit ? output.count : output.limit;
    destination->overflow = output.overflow;
    destination->invalid = output.invalid;
    return result;
}

int vfprintf(FILE *stream, const char *format, va_list arguments)
{
    struct wcrt_output output = {stream, NULL, 0, 0, 0, 0};
    int result;
    if (__wcrt_lock_stream(stream) != 0) return -1;
    result = wcrt_format(&output, format, arguments);
    __wcrt_unlock_stream(stream);
    return result;
}

int vprintf(const char *format, va_list arguments)
{
    return vfprintf(stdout, format, arguments);
}

int vsprintf(char *destination, const char *format, va_list arguments)
{
    struct wcrt_output output = {NULL, destination, 0, 0, 0, 0};
    return wcrt_format(&output, format, arguments);
}

int vsnprintf(char *destination, size_t size, const char *format,
    va_list arguments)
{
    struct wcrt_output output = {
        NULL, destination, 0, size > 0 ? size - 1 : 0, 1, 0
    };
    int result = wcrt_format(&output, format, arguments);
    if (size > 0 && destination != NULL) {
        size_t end = output.count < size ? output.count : size - 1;
        destination[end] = '\0';
    }
    return result;
}

int _vsnprintf(char *destination, size_t size, const char *format,
    va_list arguments)
{
    struct wcrt_output output = {0};
    int result;
    if (destination != NULL && size == 0) return -1;
    output.string = destination;
    output.limit = size;
    output.bounded = 1;
    result = wcrt_format(&output, format, arguments);
    if (destination == NULL && size == 0) return result;
    if (result >= 0 && (size_t)result < size) destination[result] = '\0';
    if (result >= 0 && (size_t)result > size) return -1;
    return result;
}

int __cdecl __ms_vsnprintf(char *destination, size_t count,
    const char *format, va_list arguments)
{
    return vsnprintf(destination, count, format, arguments);
}

int fprintf(FILE *stream, const char *format, ...)
{
    va_list arguments;
    int result;
    va_start(arguments, format);
    result = vfprintf(stream, format, arguments);
    va_end(arguments);
    return result;
}

int printf(const char *format, ...)
{
    va_list arguments;
    int result;
    va_start(arguments, format);
    result = vprintf(format, arguments);
    va_end(arguments);
    return result;
}

int sprintf(char *destination, const char *format, ...)
{
    va_list arguments;
    int result;
    va_start(arguments, format);
    result = vsprintf(destination, format, arguments);
    va_end(arguments);
    return result;
}

int snprintf(char *destination, size_t size, const char *format, ...)
{
    va_list arguments;
    int result;
    va_start(arguments, format);
    result = vsnprintf(destination, size, format, arguments);
    va_end(arguments);
    return result;
}

int _snprintf(char *destination, size_t size, const char *format, ...)
{
    va_list arguments;
    int result;
    va_start(arguments, format);
    result = _vsnprintf(destination, size, format, arguments);
    va_end(arguments);
    return result;
}
