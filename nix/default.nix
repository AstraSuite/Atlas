{
  lib,
  rustPlatform,
  pkg-config,
  qt6,
  symlinkJoin,
  writeShellScriptBin,
  glib,
  xdg-utils,
  git,
  ffmpeg,
  imagemagick,
  exiv2,
  p7zip,
  gnutar,
  gzip,
  bzip2,
  xz,
  zip,
  unzip,
  withGit ? true,
  withMediaTools ? true,
  withArchiveTools ? true,
}: let
  cargoToml = lib.importTOML ../Cargo.toml;

  # cxx-qt-build queries a single qmake installation for Qt headers, libs, and
  # libexec tools (moc, rcc, qmlcachegen). Combine the split Nixpkgs Qt6 outputs
  # into a unified prefix and wrap qmake -query to point at it.
  qtCombined = symlinkJoin {
    name = "qt6-combined";
    paths = [
      qt6.qtbase
      qt6.qtdeclarative
      qt6.qtshadertools
      qt6.qtsvg
      qt6.qtmultimedia
    ];
  };

  qmakeWrapper = writeShellScriptBin "qmake" ''
    if [ "$1" = "-query" ]; then
      case "$2" in
        QT_INSTALL_LIBS|QT_HOST_LIBS) echo "${qtCombined}/lib"; exit 0 ;;
        QT_INSTALL_HEADERS|QT_HOST_HEADERS) echo "${qtCombined}/include"; exit 0 ;;
        QT_INSTALL_PREFIX|QT_HOST_PREFIX) echo "${qtCombined}"; exit 0 ;;
        QT_INSTALL_PLUGINS|QT_HOST_PLUGINS) echo "${qtCombined}/lib/qt-6/plugins"; exit 0 ;;
        QT_INSTALL_LIBEXECS|QT_HOST_LIBEXECS|QT_INSTALL_LIBEXECS/get|QT_HOST_LIBEXECS/get) echo "${qtCombined}/libexec"; exit 0 ;;
        QT_INSTALL_BINS|QT_HOST_BINS|QT_INSTALL_BINS/get|QT_HOST_BINS/get) echo "${qtCombined}/bin"; exit 0 ;;
      esac
    fi
    exec ${qt6.qtbase}/bin/qmake "$@"
  '';

  runtimeDeps =
    [
      glib
      xdg-utils
    ]
    ++ lib.optionals withGit [git]
    ++ lib.optionals withMediaTools [
      ffmpeg
      imagemagick
      exiv2
    ]
    ++ lib.optionals withArchiveTools [
      p7zip
      gnutar
      gzip
      bzip2
      xz
      zip
      unzip
    ];
in
  rustPlatform.buildRustPackage rec {
    pname = cargoToml.package.name;
    version = cargoToml.package.version;

    src = lib.fileset.toSource {
      root = ./..;
      fileset = lib.fileset.unions [
        ../Cargo.toml
        ../Cargo.lock
        ../build.rs
        ../LICENSE
        ../src
        ../native
        ../qml
        ../assets
      ];
    };

    cargoLock = {
      lockFile = ../Cargo.lock;
    };

    # Provide version explicitly so build.rs does not invoke git in the sandbox.
    ATLAS_VERSION = version;

    nativeBuildInputs = [
      pkg-config
      qt6.qtshadertools
      qt6.wrapQtAppsHook
    ];

    buildInputs = [
      qt6.qtbase
      qt6.qtdeclarative
      qt6.qtshadertools
      qt6.qtsvg
      qt6.qtmultimedia
    ];

    preBuild = ''
      mkdir -p .qmake-bin
      ln -sf "${qmakeWrapper}/bin/qmake" .qmake-bin/qmake
      ln -sf "${qmakeWrapper}/bin/qmake" .qmake-bin/qmake6
      export PATH="$(pwd)/.qmake-bin:$PATH"
      export QMAKE="$(pwd)/.qmake-bin/qmake"
      export QT_INSTALL_LIBS="${qtCombined}/lib"
      export QT_INSTALL_HEADERS="${qtCombined}/include"
      export QT_INSTALL_PREFIX="${qtCombined}"
      export QT_HOST_LIBEXECS="${qtCombined}/libexec"
      export QT_INSTALL_LIBEXECS="${qtCombined}/libexec"
    '';

    postInstall = ''
      install -Dm644 assets/atlas.desktop "$out/share/applications/atlas.desktop"
      install -Dm644 assets/atlas.svg "$out/share/icons/hicolor/scalable/apps/atlas.svg"
      install -Dm644 assets/atlas.svg "$out/share/pixmaps/atlas.svg"
      install -Dm644 LICENSE "$out/share/licenses/${pname}/LICENSE"
    '';

    qtWrapperArgs = [
      "--prefix"
      "PATH"
      ":"
      (lib.makeBinPath runtimeDeps)
      "--set-default"
      "QT_QUICK_CONTROLS_STYLE"
      "Basic"
      "--unset"
      "QT_STYLE_OVERRIDE"
    ];

    passthru = {
      inherit qtCombined qmakeWrapper;
    };

    meta = with lib; {
      description = "Fast, lightweight Material Design 3 file manager built with Rust, Qt 6, and QML";
      homepage = "https://github.com/AstraSuite/Atlas";
      license = licenses.gpl3Only;
      platforms = platforms.linux;
      mainProgram = "atlas";
    };
  }
