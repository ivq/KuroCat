# Arch Linux package from the working tree

Run `makepkg` in this directory to build a package from the current checkout,
including uncommitted changes. The source is copied into makepkg's build directory
before applying the patch that disables the in-app updater. Update `pkgver` in
`PKGBUILD` when the project version changes.
