#pragma once

#include <string>
#include <string_view>
#include <vector>
#include "NovaUI3/Delegate.h"
#include "NovaUI3/Element.h"

namespace novaui3 {

class FileDropTargetWidget : public UIElement {
public:
    FileDropTargetWidget();

    void SetAcceptExtensions(std::vector<std::string> exts);
    [[nodiscard]] bool AcceptsPath(std::string_view path) const;
    [[nodiscard]] bool IsDragOver() const noexcept { return m_dragOver; }

    void SetDragOver(bool over) noexcept { m_dragOver = over; MarkDirty(DirtyFlags::Paint); }
    std::vector<std::string> HandleDrop(const std::vector<std::string>& paths);

    Delegate<const std::vector<std::string>&>& OnFilesDropped() noexcept { return m_onFilesDropped; }

    bool ApplyXmlAttribute(std::string_view name, std::string_view evalVal, const StyleSheet& sheet) override;

private:
    std::vector<std::string> m_acceptExts;
    bool m_dragOver{false};
    Delegate<const std::vector<std::string>&> m_onFilesDropped;
};

} // namespace novaui3
