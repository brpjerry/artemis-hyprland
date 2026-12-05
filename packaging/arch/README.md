# Arch Linux package

`PKGBUILD` builds the `artemis-hyprland` pacman package. It provides
`artemis-qt` and conflicts with both `artemis-qt` and `artemis-qt-git`.

## CI and releases

- **CI:** `.github/workflows/ci.yml` verifies version sync between
  `app/version.txt` and `packaging/arch/PKGBUILD`, builds the package inside a
  clean Arch Linux container via `brpjerry/workflows/actions/arch-build`
  (`git-local` mode), runs clean-container installation, `pacman -Qkk`,
  `namcap`, desktop-file validation, and `packaging/arch/check.sh` via
  `brpjerry/workflows/actions/arch-check`, and uploads the built package as a
  workflow artifact (`ci-arch`).
- **Releases:** push a tag `v<version>` (e.g. `v0.7.2`) to publish
  `artemis-hyprland-<pkgver>-<pkgrel>-x86_64.pkg.tar.zst` and a unified
  `SHA256SUMS` to GitHub Releases via `.github/workflows/release.yml`. Both
  `app/version.txt` and `packaging/arch/PKGBUILD` must match the tag;
  mismatches fail preflight.
- **Rebuilds:** to rebuild an existing release (for example, after an Arch
  library soname bump), push an immutable rebuild tag `v<version>-<pkgrel>`
  with `pkgrel >= 2` (e.g. `v0.7.2-2`) pointing at the same commit. Preflight
  and `arch-build` stamp the new `pkgrel` automatically without mutating
  earlier releases. You can also trigger `release.yml` manually via
  `workflow_dispatch` with an existing tag.

## Installing from Releases

Download the `artemis-hyprland-<pkgver>-<pkgrel>-x86_64.pkg.tar.zst` package
and `SHA256SUMS` from [GitHub Releases](https://github.com/brpjerry/artemis-hyprland/releases),
verify the checksum, and install with `pacman -U`:

```sh
sha256sum -c SHA256SUMS
sudo pacman -U ./artemis-hyprland-*.pkg.tar.zst
```

## Building locally

On Arch Linux, a plain `makepkg` builds the tagged release `v$pkgver` from
GitHub:

```sh
cd packaging/arch && makepkg -si
```

To build the current local commit instead (matching CI's `git-local` mode):

```sh
cd packaging/arch
_source="git+file://$(git rev-parse --show-toplevel)" \
  _ref="commit=$(git rev-parse HEAD)" \
  makepkg -si
```
