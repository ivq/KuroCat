# Arch Linux package from the working tree

Run `makepkg` in this directory to build a package from the current checkout,
including uncommitted changes. The source is copied into makepkg's build directory
before applying the patch that disables the in-app updater. Update `pkgver` in
`PKGBUILD` when the project version changes.

On Wayland, the package installs a system D-Bus helper. Launch KuroCat and
approve the Polkit prompt; use the tray menu to retry if authorization fails.
If an older KuroCat uaccess rule was installed manually, remove it separately
to revoke its broader session-wide device access.
