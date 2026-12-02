# REQ-0122 GCC WFC CLI and runtime with the shared controls

The x86 and x64 GNU builds shall support WFC's shared-control configuration.
Build the CLI and runtime DLL from the shared CMake target graph and link
them with the four qualified control import libraries. Verify that each
binary imports the corresponding control DLLs and WCRT. Match the controls
to the WFC revision, GNU toolchain, and WCRT binary used for the consumer.

Run the WFC CLI tests with the shared controls adjacent to the CLI.
Use that CLI to produce a native dynamic package and exercise its adjacent
launcher, runtime DLL, and shared controls.
