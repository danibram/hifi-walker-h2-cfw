# Publishing H2 Classic

## Scope

Publish the reviewed Classic source and patch series, builder, source hashes,
editor, tests, documentation, and source tags from the `H2-Firmware-Lab`
directory. The release history starts with four entries.

| Tag | Release |
| --- | --- |
| `stock-v2.3` | Official HiFi Walker H2 USB-C V2.3 and its SHA-256 |
| `r12-reference` | Valkavalhalla’s Cassette R12 patch scripts and upstream download |
| `v0.1.0` | Classic playback fixes and source archive |
| `v0.2.0-dev.3` | Classic UI preview, source archive, build information, and firmware checksum |
| `v0.3.0` | H2 Classic release with an installable update, source archive, and checksums |

Attach approved firmware and source archives to the corresponding GitHub
release. Keep the links to the official stock image and inherited source
available for builders. [Build inputs and credits](../README.md)

Keep these files local.

- Intermediate firmware images, binary deltas, extracted executables and
  filesystems, and compiled add-ons.
- The inherited R11 archive and fixtures, Fathom and Rockbox bundles,
  recovery tools, bootloader dumps, device backups, and previous SD updates.
- Personal configurations, test media, and local font files, including
  Helvetica and the Chicago variants.

The downstream diffs include some inherited lines as context or removals.
Retain the upstream credits and any required notices. Review permissions
for the upstream code, stock firmware, and inherited fonts separately from
the license for Classic's own code and documentation. [Original release](https://www.reddit.com/r/DigitalAudioPlayer/comments/1we7ioe/hifi_walker_h2_custom_firmware_screenoff_controls/) ·
[GitHub licensing guide](https://docs.github.com/en/repositories/managing-your-repositorys-settings-and-features/customizing-your-repository/licensing-a-repository)

## From a local snapshot to a release

1. Set `VERSION` and update `CHANGELOG.md`. Commit and tag the candidate
   locally, then build it from a clean checkout using the pinned inputs.
   Run the package verification and record `BUILD-INFO.txt`, the output
   SHA-256, and the builder and tool versions used.
2. Test that exact package on a USB-C H2. Record the hardware revision and
   results for playback, seeking, screen-off controls, wheel navigation,
   font and layout reloads, and the four Now Playing views when present.
3. Inspect `git ls-tree -r --name-only <tag>` for every tag and review all
   history intended for publication. Verify permissions and credits before
   pushing any of those commits.
4. Enable **Settings → Releases → Enable release immutability** on GitHub
   before publishing. Push the tested version tag once the source is ready
   to share. [GitHub settings for immutable releases](https://docs.github.com/en/code-security/how-tos/secure-your-supply-chain/establish-provenance-and-integrity/prevent-release-changes)
5. Download the `source-release` artifact from the **Source release archive**
   workflow for that tag. Attach its `.tar.gz`, `RELEASE-INFO.txt`, and
   `SHA256SUMS.txt` to the release draft for the existing tag. Include a link
   to the full commit SHA and the relevant changelog entry in the release notes.
   Publish after checking the draft and all three attachments.

## Verify a GitHub release

The workflow checks that the tag matches `VERSION` and that its checkout
matches the commit recorded by GitHub for the run. It archives that commit
with `git archive` and signs the provenance of the archive and
`RELEASE-INFO.txt`. The workflow runs for version tags that contain it.
Publishing an immutable release locks its tag and assets and gives the
release its own signed attestation.
[Build attestations](https://docs.github.com/en/actions/how-tos/secure-your-work/use-artifact-attestations/use-artifact-attestations) ·
[Immutable releases](https://docs.github.com/en/code-security/concepts/supply-chain-security/immutable-releases)

Use a current GitHub CLI with `gh release verify-asset` and
`gh attestation verify --source-digest` support. With the release tag fetched
in your local clone, set `repo` and `tag` to the release you want to check.
The SHA used for verification comes from Git.

```sh
repo=OWNER/REPO
tag=v0.3.0
commit=$(git rev-parse --verify "refs/tags/$tag^{commit}")
archive="H2-Classic-$tag-source.tar.gz"
gh release verify "$tag" --repo "$repo"
gh release download "$tag" --repo "$repo" --pattern "$archive"
gh release verify-asset "$tag" "$archive" --repo "$repo"
gh attestation verify "$archive" --repo "$repo" \
  --signer-workflow "$repo/.github/workflows/source-release.yml" \
  --source-ref "refs/tags/$tag" --source-digest "$commit"
```

The attached archive is the file covered by these checks. GitHub generates
its standard **Source code** downloads on request. For firmware downloads,
check the separate firmware SHA-256 and use `BUILD-INFO.txt` to identify the
source commit.
[Release integrity checks](https://docs.github.com/en/code-security/how-tos/secure-your-supply-chain/secure-your-dependencies/verify-release-integrity) ·
[Attestation verification options](https://cli.github.com/manual/gh_attestation_verify)

## Keep rollback copies

Keep the full directory of each known-good local build. Its checksum
identifies the exact package. The source tag gives a way to rebuild the
same patch set. Tool versions and UBIFS identifiers can change the resulting
bytes between builds. [Rollback and debugging](../CONTRIBUTING.md#rollback)
