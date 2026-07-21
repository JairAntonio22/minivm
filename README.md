# MiniVM

MiniVM is a small, deterministic 16-bit stack virtual machine implemented in C99.

## Development environment

Enter the minimal build environment with:

```sh
nix develop
```

It provides TCC, GNU Make, SDL2 and `pkg-config`. Build the project with:

```sh
make
```

Editor tooling is available separately so that it does not increase the minimal environment:

```sh
nix develop .#ide
```

The IDE environment adds `clangd` and `clang-format`. Editors should use the repository's
`.clang-format` file. Developers who already have compatible tools installed may use them without
entering the IDE environment.

Generate `compile_commands.json` for `clangd` with:

```sh
make compdb
```

This command uses Bear from the IDE environment and forces recompilation so every project component
is recorded.
