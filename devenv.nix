{ pkgs, ... }:

{
  packages = [
    pkgs.ninja
    pkgs.go-task
  ];

  languages.c.enable = true;
  languages.cplusplus.enable = true;

  languages.python = {
    enable = true;
    package = pkgs.python314;
  };
}
