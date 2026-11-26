# Publishing H2 Classic

## Scope

The first public release is a **source release** from the `H2-Firmware-Lab`
directory. Include the reviewed Classic source and patch series, builder,
source hashes, editor, tests, documentation, and source tags. Point builders
to HiFi Walker for the exact stock image and to Valkavalhalla for the inherited
R11 source in the R12 archive. [Build inputs and credits](../README.md)

Keep these files local.

- Stock, R11, R12, and Classic firmware images, binary deltas, extracted
  executables and filesystems, and compiled add-ons.
- The inherited R11 archive and fixtures, Fathom and Rockbox bundles,
  recovery tools, bootloader dumps, device backups, and previous SD updates.
- Personal configurations, test media, and local font files, including
  Helvetica and the Chicago variants.

The downstream diffs include some inherited lines as context or removals.
Confirm permission to distribute them with Valkavalhalla and retain any
required notices. Choose a license for the project's own code and documentation
before the public source release. Review the source permissions independently
of the inherited font license. [Original release](https://www.reddit.com/r/DigitalAudioPlayer/comments/1we7ioe/hifi_walker_h2_custom_firmware_screenoff_controls/) ·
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
4. Publish the tested tag. Link to the source and build instructions in
   the release notes.
   Treat any future binary download as a separate distribution decision.

Keep the full directory of each known-good local build. Its checksum
identifies the exact package. The source tag gives a way to rebuild the
same patch set. Tool versions and UBIFS identifiers can change the resulting
bytes between builds. [Rollback and debugging](../CONTRIBUTING.md#rollback)
