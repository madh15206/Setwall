#pragma once

// A decision uses the current Explorer window tree, never the product name.
enum class Layout { Missing, Classic, Raised };
struct ShellEvidence {
    bool shellOwned;
    bool directIcons;
    bool childWorker;
    bool noRedirection;
    bool layeredIcons;
    bool classicWorker;
};

constexpr Layout chooseLayout(ShellEvidence s) {
    if (!s.shellOwned) return Layout::Missing;
    if (s.directIcons && (s.childWorker || (s.noRedirection && s.layeredIcons)))
        return Layout::Raised;
    // A second top-level worker on a raised shell may be unrelated.
    if (s.classicWorker && !s.noRedirection) return Layout::Classic;
    return Layout::Missing;
}
