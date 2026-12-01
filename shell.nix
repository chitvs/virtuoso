# development shell: run `nix-shell` in this folder, then `make`
{ pkgs ? import <nixpkgs> { } }:

pkgs.mkShell {
  packages = with pkgs; [
    gcc
    gnumake
    gdb
  ];
}
