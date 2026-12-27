# Recovered Classic source and model inputs

This branch attaches a recovery commit to the original Classic 8.2.6 RC4 commit `e031c01`. Only this directory was added. Its commit date records the backup. The dates, order and Git IDs of any earlier snapshots cannot be established from these files. Use [development-8.2.6](https://github.com/darylbwickham-design/OvertimeClassic/tree/development-8.2.6) for development.

## Source records

- **8.1.1** preserves the Highwater descriptor, source, resources, design, tooling and notes from the archived OvertimeDev directory. A native test report is omitted.
- **8.2.1 through 8.2.5 candidates** preserve available authored C++ and selected packaging scripts. The 8.2.1 through 8.2.3 directories use the Steam source copies. The corresponding Epic sources were equivalent apart from generated build files. The 8.2.4 and 8.2.5 directories contain source recovered from working copies. Version labels follow those copies and the packaging scripts. Some sets are partial. The 8.2.3 hotfix script reused the 8.2.1 label.
- **8.2.2-original** retains the original descriptor and five individual source files found separately. The historical Git tag `v8.2.2` on the development branch has a different descriptor.
- Historical packaging scripts describe the old workspace and depend on external tools. Treat them as records. Use the current build tools for Classic development.

The [file manifest](file-manifest.json) gives the archived bytes and SHA-256 of each of the 4,146 recovered files. Each file was compared with the corresponding backup index or alignment manifest. In the 8.2.1 candidate, the absolute include of `LanceRuntime.inl` in `Station.cpp` was changed to use the local filename. Both hashes are recorded. The [package receipts](package-receipts.json) preserve names, sizes and digests from earlier records for nine packages. These historical digests are evidence from the records. They have no verified mapping to a specific Git commit.

## Editable art

- **Art** contains the Drill, Rift, Details and Mirror raw geometry and image inputs from the Classic art backup. Overlapping paths in distinct sets retain their original bytes. Git stores matching objects once.
- **PreGrid-821** contains 78 raw models from the pre-alignment reference. **8.2.6-grid** contains the 78 corresponding corrected raw models, layout and saved model records. Each corrected model matches its record and the alignment manifest. Asset hashes in those records refer to the input before the Classic re-save. The Classic assets under `Content/Works` are the re-saved Highwater files.

Keep these materials separate from the active plugin. This archive contains no SDK, external plugin, game installation, signed package or private key. The historical branch adds about 5.5 GB of files when checked out. To work only on Classic source, clone just the development branch with `git clone --single-branch --branch development-8.2.6 https://github.com/darylbwickham-design/OvertimeClassic.git`.
