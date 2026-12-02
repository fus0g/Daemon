# SPDX-License-Identifier: GPL-3.0-or-later
# Wraps the release tarball:
#   nix-build -E 'with import <nixpkgs> {}; callPackage ./package.nix { src = ./daemon-ide-X-linux-x86_64.tar.xz; version = "X"; }'
{ lib, stdenv, autoPatchelfHook, wayland, libxkbcommon, vulkan-loader, src, version }:

stdenv.mkDerivation {
  pname = "daemon-ide";
  inherit src version;

  nativeBuildInputs = [ autoPatchelfHook ];
  buildInputs = [ stdenv.cc.cc.lib wayland libxkbcommon vulkan-loader ];
  runtimeDependencies = [ vulkan-loader ];
  dontStrip = true;

  installPhase = ''
    runHook preInstall
    mkdir -p $out
    cp -r bin lib share $out/
    echo managed > $out/share/daemon/INSTALL_FORMAT   # Nix updates it, not Daemon
    runHook postInstall
  '';

  meta = {
    description = "Native Wayland + Vulkan C++ IDE";
    homepage = "https://github.com/fus0g/Daemon";
    license = lib.licenses.gpl3Plus;
    platforms = [ "x86_64-linux" ];
    mainProgram = "daemon";
  };
}
