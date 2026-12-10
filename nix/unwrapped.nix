{
  lib,
  stdenv,
  cmake,
  cmark,
  gamemode,
  jdk17,
  kdePackages,
  ninja,
  pkg-config,
  qrencode,
  self,
  stripJavaArchivesHook,
  tomlplusplus,
  zlib,
  msaClientID ? null,
  libarchive,
}:

let
  date =
    let
      # YYYYMMDD
      date' = lib.substring 0 8 self.lastModifiedDate;
      year = lib.substring 0 4 date';
      month = lib.substring 4 2 date';
      date = lib.substring 6 2 date';
    in
    if (self ? "lastModifiedDate") then
      lib.concatStringsSep "-" [
        year
        month
        date
      ]
    else
      "unknown";
in

stdenv.mkDerivation {
  pname = "prismalauncher-unwrapped";
  version = "12.0-unstable-${date}";

  src = lib.fileset.toSource {
    root = ../.;
    fileset = lib.fileset.unions [
      ../CMakeLists.txt
      ../COPYING.md
      ../LICENSES

      ../buildconfig
      ../cmake
      ../launcher
      ../libraries
      ../program_info
      ../tests
    ];
  };

  # Ensure that instance shortcuts point to our final wrapper, rather than this unwrapped version
  postPatch = ''
    substituteInPlace launcher/minecraft/ShortcutUtils.cpp \
      --replace-fail 'QApplication::applicationFilePath()' 'QProcessEnvironment::systemEnvironment().value("NIX_LAUNCHER_WRAPPER", "${placeholder "out"}/bin/prismalauncher")'
  '';

  nativeBuildInputs = [
    cmake
    ninja
    kdePackages.extra-cmake-modules
    pkg-config
    jdk17
    stripJavaArchivesHook
  ];

  buildInputs = [
    cmark
    kdePackages.qtbase
    kdePackages.qtnetworkauth
    qrencode
    libarchive
    tomlplusplus
    zlib
  ]
  ++ lib.optional stdenv.hostPlatform.isLinux gamemode;

  cmakeFlags = [
    # downstream branding
    (lib.cmakeFeature "Launcher_BUILD_PLATFORM" "nixpkgs")
  ]
  ++ lib.optionals (msaClientID != null) [
    (lib.cmakeFeature "Launcher_MSA_CLIENT_ID" (toString msaClientID))
  ]
  ++ lib.optionals stdenv.hostPlatform.isDarwin [
    # we wrap our binary manually
    (lib.cmakeFeature "INSTALL_BUNDLE" "nodeps")
    # disable built-in updater
    (lib.cmakeFeature "MACOSX_SPARKLE_UPDATE_FEED_URL" "''")
    (lib.cmakeFeature "CMAKE_INSTALL_PREFIX" "${placeholder "out"}/Applications/")
  ];

  doCheck = true;

  dontWrapQtApps = true;

  meta = {
    description = "Independent open-source launcher for the Horizon ecosystem";
    longDescription = ''
      Prisma Launcher is a Horizon-native fork of Prism Launcher for managing
      isolated instances, Horizon mods, worlds, and resource/shader packs.
      Not an official Minecraft product. Not approved by or associated with Mojang or Microsoft.
    '';
    homepage = "https://github.com/tuxpepe1893/prisma-launcher";
    license = lib.licenses.gpl3Only;
    maintainers = [ ];
    mainProgram = "prismalauncher";
    platforms = lib.platforms.linux ++ lib.platforms.darwin;
  };
}
