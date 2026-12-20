{
  description = "Chip-8 Development Enviornment Flake";

  inputs = {
    nixpkgs.url = "github:NixOS/nixpkgs/nixos-unstable";
    flake-utils.url = "github:numtide/flake-utils";
  };

  outputs = { self, nixpkgs, flake-utils }:
    flake-utils.lib.eachDefaultSystem (system:
      let
        pkgs = import nixpkgs { inherit system; };
      in
      {
        devShells.default = pkgs.mkShell {
          packages = with pkgs; [

            # HOW TO ADD PACKAGES
            # - Regular tools: add the name, e.g. redis, git, jq
            #   Find names with: nix search nixpkgs <name>
            # - Python with libraries (swap in the version you want):
            #   (python314.withPackages (ps: with ps; [
            #     requests
            #     pytest
            #   ]))
            #   Find library names with: nix search nixpkgs python314Packages.<name>
            # - After editing, exit and run `nix develop` again.
            # - In a git repo, new files must be `git add`ed for flakes to see them.

            clang-tools
            cmake
            ninja
            pkg-config
            sdl3
            catch2_3
          ] ++ lib.optionals stdenv.hostPlatform.isLinux [ gdb ]
          ++ lib.optionals stdenv.hostPlatform.isDarwin [ lldb ];

          shellHook = ''
            exec zsh
          '';

        };
      });
}
