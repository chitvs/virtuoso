# development shell: run `nix-shell` in this folder, then `make`
{ pkgs ? import <nixpkgs> { } }:

pkgs.mkShell {
  packages = with pkgs; [
    gcc
    gnumake
    gdb
  ];

  # nixpkgs strips -march=native by default to keep builds reproducible,
  # but we want the engine optimized for this machine
  NIX_ENFORCE_NO_NATIVE = 0;
}
