#!/bin/bash
# Pushes each package folder's PKGBUILD and .SRCINFO to its AUR repository,
# creating the package there on its first push.
#
#   packaging/publish-aur.sh 1.4.0                   # all three packages
#   packaging/publish-aur.sh 1.4.0 astra-atlas-bin   # just one
#
# Needs an SSH key the AUR accepts for these packages. Run update.sh first.
set -euo pipefail

cd "$(dirname "$0")"
version=${1:?usage: publish-aur.sh <version, without the leading v> [package...]}
shift
if [ $# -eq 0 ]; then
	set -- astra-atlas astra-atlas-git astra-atlas-bin
fi

for pkg in "$@"; do
	work=$(mktemp -d)
	# A package that doesn't exist yet clones as an empty repository.
	git clone --quiet "ssh://aur@aur.archlinux.org/${pkg}.git" "${work}"
	cp "${pkg}/PKGBUILD" "${pkg}/.SRCINFO" "${work}/"
	git -C "${work}" add PKGBUILD .SRCINFO
	if git -C "${work}" diff --cached --quiet; then
		echo "${pkg}: already up to date"
	else
		git -C "${work}" commit --quiet -m "Update to ${version}"
		# The AUR only accepts master.
		git -C "${work}" push --quiet origin HEAD:master
		echo "${pkg}: pushed ${version}"
	fi
	rm -rf "${work}"
done
