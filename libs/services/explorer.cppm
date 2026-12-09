// SPDX-License-Identifier: MIT
// daemon.services.explorer — the file-tree model and file operations live in darksister (darksister.filetree); this module keeps Daemon's names.
export module daemon.services.explorer;
export import darksister.filetree;

export namespace ide {
using darksister::FileNode;
using darksister::DirWatcher;
using Explorer = darksister::FileTree;
namespace fsops = darksister::fsops;
}  // namespace ide
