#include "NovaUI3/Widgets/System/FileDropTarget.h"
#include "NovaUI3/StringUtils.h"
#include "NovaUI3/Widgets/FileDropTarget.gen.hpp"
#include "NovaUI3/Widgets/WidgetRegistry.h"

namespace novaui3 {

FileDropTargetWidget::FileDropTargetWidget()
    : UIElement(std::string(generated::FileDropTargetGen::kTagName), ElementType::Border) {
    interactive = true;
}

void FileDropTargetWidget::SetAcceptExtensions(std::vector<std::string> exts) {
    m_acceptExts.clear();
    for (auto& e : exts) {
        std::string low = ToLower(Trim(e));
        if (!low.empty()) m_acceptExts.push_back(std::move(low));
    }
}

bool FileDropTargetWidget::AcceptsPath(std::string_view path) const {
    if (m_acceptExts.empty()) return true;
    const std::string low = ToLower(path);
    for (const auto& ext : m_acceptExts) {
        if (low.ends_with(ext)) return true;
    }
    return false;
}

std::vector<std::string> FileDropTargetWidget::HandleDrop(const std::vector<std::string>& paths) {
    m_dragOver = false;
    std::vector<std::string> accepted;
    for (const auto& p : paths) {
        if (AcceptsPath(p)) accepted.push_back(p);
    }
    if (!accepted.empty()) m_onFilesDropped.Broadcast(accepted);
    MarkDirty(DirtyFlags::Paint);
    return accepted;
}

bool FileDropTargetWidget::ApplyXmlAttribute(
    std::string_view name, std::string_view evalVal, const StyleSheet& /*sheet*/) {
    if (name == generated::FileDropTargetGen::Props::kAcceptExtensions) {
        SetAcceptExtensions(SplitCsv(evalVal));
        return true;
    }
    return false;
}

} // namespace novaui3

NOVAUI_REGISTER_WIDGET(FileDropTarget, ::novaui3::FileDropTargetWidget, "FileDropTarget")
