{ pkgs, config, ... }:

{
  # CPM downloads each C++ dependency once, not once for every new build folder.
  env.CPM_SOURCE_CACHE = "${config.devenv.state}/cpm";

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

  # Formats staged C and C++ files on commit, with the clang-format of this shell.
  git-hooks.hooks.clang-format = {
    enable = true;
    package = pkgs.clang-tools;
    types_or = [ "c" "c++" ];
  };
}
