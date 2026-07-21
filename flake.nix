{
  description = "Minimal, portable development environment for MiniVM";

  inputs.nixpkgs.url = "github:NixOS/nixpkgs/nixos-26.05";

  outputs =
    { nixpkgs, ... }:
    let
      supportedSystems = [
        "x86_64-linux"
        "aarch64-linux"
        "x86_64-darwin"
        "aarch64-darwin"
      ];

      forAllSystems = nixpkgs.lib.genAttrs supportedSystems;
    in
    {
      devShells = forAllSystems (
        system:
        let
          pkgs = import nixpkgs { inherit system; };
          basePackages = with pkgs; [
            gnumake
            pkg-config
            SDL2
            tinycc
          ];

          mkMiniVMShell = extraPackages: pkgs.mkShellNoCC {
            packages = basePackages ++ extraPackages;
            CC = pkgs.lib.getExe' pkgs.tinycc "tcc";
          };
        in
        {
          default = mkMiniVMShell [ ];
          ide = mkMiniVMShell [
            pkgs.bear
            pkgs.clang-tools
          ];
        }
      );
    };
}
