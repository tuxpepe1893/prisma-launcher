# Prisma Launcher Nix Packaging

This repository provides a Nix flake (`flake.nix`) for building **Prisma Launcher** from source.

## Using the Flake

Add `github:tuxpepe1893/prisma-launcher` to your flake inputs and reference `packages.${system}.default` (or `overlays.default`), or run directly:

```sh
nix run github:tuxpepe1893/prisma-launcher
```

To enter a development shell locally:

```sh
nix develop
```
