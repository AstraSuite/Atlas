{
  lib,
  stdenv,
  cmake,
  ninja,
  pkg-config,
  qt6,
  kdePackages,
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
  version ? "0-unstable",
  withKioExtras ? true,
  withPdf ? true,
  withGit ? true,
  withMediaTools ? true,
  withArchiveTools ? true,
}: let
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
  stdenv.mkDerivation (finalAttrs: {
    pname = "atlas";
    inherit version;

    src = lib.fileset.toSource {
      root = ./..;
      fileset = lib.fileset.unions [
        ../CMakeLists.txt
        ../cmake
        ../src
        ../qml
        ../assets
        ../third_party
        ../tests
        ../LICENSE
        ../THIRD_PARTY_NOTICES.md
      ];
    };

    # Provide version explicitly so cmake/version.cmake does not invoke git in the sandbox.
    env.ATLAS_VERSION = finalAttrs.version;

    nativeBuildInputs = [
      cmake
      ninja
      pkg-config
      qt6.qtshadertools
      qt6.wrapQtAppsHook
    ];

    buildInputs =
      [
        qt6.qtbase
        qt6.qtdeclarative
        qt6.qtmultimedia
        qt6.qtsvg
        qt6.qtwayland
        qt6.qtshadertools
        kdePackages.kio
        kdePackages.solid
        kdePackages.kbookmarks
        kdePackages.kfilemetadata
        kdePackages.kcoreaddons
        kdePackages.kservice
      ]
      ++ lib.optionals withKioExtras [
        kdePackages.kio-extras
      ]
      ++ lib.optionals withPdf [
        qt6.qtwebengine
      ];

    cmakeFlags = [
      (lib.cmakeFeature "CMAKE_BUILD_TYPE" "Release")
      (lib.cmakeBool "BUILD_TESTING" true)
    ];

    doCheck = true;

    checkPhase = ''
      runHook preCheck
      ctest --output-on-failure
      runHook postCheck
    '';

    postInstall = ''
      install -Dm644 "$src/LICENSE" "$out/share/licenses/${finalAttrs.pname}/LICENSE"
      install -Dm644 "$src/THIRD_PARTY_NOTICES.md" "$out/share/licenses/${finalAttrs.pname}/THIRD_PARTY_NOTICES.md"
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

    meta = {
      description = "Fast, lightweight Material Design 3 file manager built with C++, Qt 6, KDE Frameworks 6, and QML";
      homepage = "https://github.com/AstraSuite/Atlas";
      license = lib.licenses.gpl3Only;
      platforms = lib.platforms.linux;
      mainProgram = "atlas";
    };
  })
