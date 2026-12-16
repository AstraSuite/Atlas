{
  description = "Atlas - Fast, lightweight Material Design 3 file manager built with Rust, Qt 6, and QML";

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
  in {
    overlays.default = final: prev: {
      atlas = self.packages.${prev.stdenv.hostPlatform.system}.atlas;
    };

    packages = forAllSystems (pkgs: rec {
      atlas = pkgs.callPackage ./nix {};
      default = atlas;
    });

    devShells = forAllSystems (pkgs: let
      atlasPkg = self.packages.${pkgs.stdenv.hostPlatform.system}.atlas;
      inherit (atlasPkg.passthru) qtCombined qmakeWrapper;
    in {
      default = pkgs.mkShell {
        inputsFrom = [atlasPkg];
        packages = with pkgs; [
          cargo
          rustc
          rust-analyzer
          clippy
          rustfmt
          glib
          xdg-utils
          git
        ];
        shellHook = ''
          export QMAKE="${qmakeWrapper}/bin/qmake"
          export QT_INSTALL_LIBS="${qtCombined}/lib"
          export QT_INSTALL_HEADERS="${qtCombined}/include"
          export QT_INSTALL_PREFIX="${qtCombined}"
          export QT_HOST_LIBEXECS="${qtCombined}/libexec"
          export QT_INSTALL_LIBEXECS="${qtCombined}/libexec"
        '';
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

    homeManagerModules.default = {
      config,
      lib,
      pkgs,
      ...
    }:
      with lib; let
        pkg = self.packages.${pkgs.stdenv.hostPlatform.system}.default;
        cfg = config.programs.atlas;
      in {
        options.programs.atlas = {
          enable = mkEnableOption "Atlas - Fast, lightweight Material Design 3 file manager";
          package = mkOption {
            type = types.package;
            default = pkg;
            description = "The Atlas package to use.";
          };
        };

        config = mkIf cfg.enable {
          home.packages = [cfg.package];
        };
      };

    homeModules.default = self.homeManagerModules.default;
  };
}
