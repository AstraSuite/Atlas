{
  description = "Atlas - Fast, lightweight Material Design 3 file manager built with C++, Qt 6, KDE Frameworks 6, and QML";

  inputs = {
    nixpkgs.url = "github:nixos/nixpkgs/nixos-unstable";
  };

  outputs = {
    self,
    nixpkgs,
    ...
  }: let
    systems = ["x86_64-linux" "aarch64-linux"];
    forAllSystems = fn:
      nixpkgs.lib.genAttrs systems (
        system: fn nixpkgs.legacyPackages.${system}
      );

    # Match cmake/version.cmake's untagged fallback format (0.0.YYYYMMDD) so
    # nix/default.nix never carries a stale hardcoded release number.
    version = let
      date = builtins.substring 0 8 (self.lastModifiedDate or "19700101");
    in "0.0.${date}";
  in {
    overlays.default = _final: prev: {
      atlas = prev.callPackage ./nix {inherit version;};
    };

    packages = forAllSystems (pkgs: rec {
      atlas = pkgs.callPackage ./nix {inherit version;};
      default = atlas;
    });

    devShells = forAllSystems (pkgs: let
      atlasPkg = self.packages.${pkgs.stdenv.hostPlatform.system}.atlas;
    in {
      default = pkgs.mkShell {
        inputsFrom = [atlasPkg];
        packages = with pkgs; [
          clang-tools
          gdb
          glib
          xdg-utils
          git
        ];
      };
    });

    apps = forAllSystems (pkgs: {
      default = {
        type = "app";
        program = "${self.packages.${pkgs.stdenv.hostPlatform.system}.default}/bin/atlas";
        meta.description = "Launch Atlas Material Design 3 file manager";
      };
      atlas = {
        type = "app";
        program = "${self.packages.${pkgs.stdenv.hostPlatform.system}.default}/bin/atlas";
        meta.description = "Launch Atlas Material Design 3 file manager";
      };
    });

    homeModules.default = {
      config,
      lib,
      pkgs,
      ...
    }: let
      cfg = config.programs.atlas;
    in {
      options.programs.atlas = {
        enable = lib.mkEnableOption "Atlas - Fast, lightweight Material Design 3 file manager";
        package = lib.mkOption {
          type = lib.types.package;
          default = pkgs.callPackage ./nix {inherit version;};
          description = "The Atlas package to use.";
        };
      };

      config = lib.mkIf cfg.enable {
        home.packages = [cfg.package];
      };
    };
  };
}
