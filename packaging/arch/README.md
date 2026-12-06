# Arch Linux package

`PKGBUILD` builds the `artemis-hyprland` pacman package. It provides
`artemis-qt` and conflicts with both `artemis-qt` and `artemis-qt-git`.

## CI and releases

- **CI:** `.github/workflows/ci.yml` verifies version sync between
  `app/version.txt` and `packaging/arch/PKGBUILD`, derives a unique snapshot
  version (`<version>.r<count>.g<shortsha>`) for non-release builds, builds the
  package inside a clean Arch Linux container via
  `brpjerry/workflows/actions/arch-build` (`git-local` mode), runs
  clean-container installation, `pacman -Qkk`, `namcap`, desktop-file
  validation, and `packaging/arch/check.sh` via
  `brpjerry/workflows/actions/arch-check`, and uploads the built package as a
  workflow artifact (`ci-arch`).
- **Releases:** push a tag `v<version>` (e.g. `v0.7.3`) to publish
  `artemis-hyprland-<pkgver>-<pkgrel>-x86_64.pkg.tar.zst` and a unified
  `SHA256SUMS` to GitHub Releases via `.github/workflows/release.yml`. Both
  `app/version.txt` and `packaging/arch/PKGBUILD` must match the tag;
  mismatches fail preflight.
- **Rebuilds:** for releases cut with `release.yml`, push an immutable rebuild
  tag such as `v0.7.3-2` at the original release commit (using a new
  `pkgrel >= 2` for each rebuild). Preflight and `arch-build` stamp the new
  `pkgrel` automatically without mutating earlier releases. You can also
  dispatch `release.yml` manually with an existing tag that contains the
  migrated `PKGBUILD`. The `0.7.2` release and earlier tags use the legacy
  packaging workflow.

## Installing from Releases

If you previously added the retired `[artemis-hyprland]` pacman repository,
remove that section from `/etc/pacman.conf` (or its included configuration
file) before your next `pacman -Syu`. Keep the installed package and use
`pacman -U` for future updates.

Download the `artemis-hyprland-<pkgver>-<pkgrel>-x86_64.pkg.tar.zst` package
and `SHA256SUMS` from the same [GitHub Release](https://github.com/brpjerry/artemis-hyprland/releases)
into an empty directory, verify the exact downloaded package checksum, and
install it with `pacman -U`:

```sh
pkg=artemis-hyprland-0.7.3-1-x86_64.pkg.tar.zst  # Replace with the filename you downloaded.
awk -v pkg="$pkg" '$2 == pkg' SHA256SUMS | sha256sum -c - && sudo pacman -U "./$pkg"
```

## Building locally

On Arch Linux, a plain `makepkg` builds the tagged release `v$pkgver` from
GitHub:

```sh
cd packaging/arch && makepkg -si
```

For a prerelease, set `_ref` to its upstream tag when running `makepkg`, for
example `_ref=tag=v0.8.0-rc.1 makepkg -si` from `packaging/arch`.

To build the current local commit in an isolated build directory (avoiding
cached release packages and Git mirror origin conflicts):

```sh
repo=$(git rev-parse --show-toplevel)
work=$(mktemp -d)
cp "$repo/packaging/arch/PKGBUILD" "$work/"
SRCDEST="$work" PKGDEST="$work" BUILDDIR="$work" \
  _source="git+file://$repo" _ref="commit=$(git rev-parse HEAD)" \
  makepkg --dir "$work" -si
```
