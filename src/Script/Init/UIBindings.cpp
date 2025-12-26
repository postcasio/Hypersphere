#include "Bindings.h"

#include "../Api/UI/UIIcon.h"
#include "../Api/UI/UIID.h"
#include "../Api/UI/UIWidget.h"
#include "../Api/UI/UIContainer.h"
#include "../Api/UI/UIText.h"
#include "../Api/UI/Fields/UITextField.h"
#include "../Api/UI/UIWindow.h"
#include "../Api/UI/Fields/UIFloatField.h"
#include "../Api/UI/Fields/UIIntField.h"
#include "../Api/UI/Fields/UIVecFields.h"
#include "../Api/UI/UITexture.h"
#include "../Api/UI/Fields/UISelectField.h"
#include "../Api/UI/UIButton.h"
#include "../Api/UI/UIToolbar.h"
#include "../Api/UI/UISameLine.h"
#include "../Api/UI/UIScrollableContainer.h"
#include "../Api/UI/Fields/UICheckbox.h"
#include "../Api/UI/UIWindowClass.h"
#include "../Api/UI/UIDockSpace.h"
#include "../Api/UI/UIPropertyItem.h"
#include "../Api/UI/UIPropertyList.h"
#include "../Api/UI/UISection.h"
#include "../Api/UI/UIDragSource.h"
#include "../Api/UI/UIDropTarget.h"
#include "../Api/UI/UITable.h"
#include "../Api/UI/UIRow.h"
#include "../Api/UI/UICell.h"
#include "../Api/UI/UIBrick.h"
#include "../Api/UI/UIObjectList.h"
#include "../Api/UI/UIObjectListItem.h"
#include "../Api/UI/UIHorizontalContainer.h"
#include "../Api/UI/Nodes/UINodeEditor.h"
#include "../Api/UI/Nodes/UINode.h"
#include "../Api/UI/Nodes/UIAttribute.h"
#include "../Api/UI/UIPopup.h"
#include "../Api/UI/UIMenu.h"
#include "../Api/UI/UIMenuItem.h"
#include "../Api/UI/UIMenuBar.h"

namespace HS::Script
{
    void InitializeUIBindings(JSContext* cx, JS::RootedObject& global)
    {
        Api::UI::UIIcon::Initialize(cx, global);
        Api::UI::UIID::Initialize(cx, global);
        Api::UI::UIWidget::Initialize(cx, global);
        Api::UI::UIContainer::Initialize(cx, global);
        Api::UI::UIWindow::Initialize(cx, global);
        Api::UI::UIText::Initialize(cx, global);
        Api::UI::UITexture::Initialize(cx, global);
        Api::UI::UITextField::Initialize(cx, global);
        Api::UI::UIFloatField::Initialize(cx, global);
        Api::UI::UIIntField::Initialize(cx, global);
        Api::UI::UIVec2Field::Initialize(cx, global);
        Api::UI::UIIVec2Field::Initialize(cx, global);
        Api::UI::UIUVec2Field::Initialize(cx, global);
        Api::UI::UIVec3Field::Initialize(cx, global);
        Api::UI::UIIVec3Field::Initialize(cx, global);
        Api::UI::UIUVec3Field::Initialize(cx, global);
        Api::UI::UIVec4Field::Initialize(cx, global);
        Api::UI::UIIVec4Field::Initialize(cx, global);
        Api::UI::UIUVec4Field::Initialize(cx, global);
        Api::UI::UIQuatField::Initialize(cx, global);
        Api::UI::UISelectField::Initialize(cx, global);
        Api::UI::UIButton::Initialize(cx, global);
        Api::UI::UICheckbox::Initialize(cx, global);
        Api::UI::UIToolbar::Initialize(cx, global);
        Api::UI::UISameLine::Initialize(cx, global);
        Api::UI::UIScrollableContainer::Initialize(cx, global);
        Api::UI::UIWindowClass::Initialize(cx, global);
        Api::UI::UIDockSpace::Initialize(cx, global);
        Api::UI::UIPropertyItem::Initialize(cx, global);
        Api::UI::UIPropertyList::Initialize(cx, global);
        Api::UI::UIObjectListItem::Initialize(cx, global);
        Api::UI::UIObjectList::Initialize(cx, global);
        Api::UI::UISection::Initialize(cx, global);
        Api::UI::UIDropTarget::Initialize(cx, global);
        Api::UI::UIDragSource::Initialize(cx, global);
        Api::UI::UITable::Initialize(cx, global);
        Api::UI::UIBrick::Initialize(cx, global);
        Api::UI::UIRow::Initialize(cx, global);
        Api::UI::UICell::Initialize(cx, global);
        Api::UI::UIHorizontalContainer::Initialize(cx, global);
        Api::UI::UINodeEditor::Initialize(cx, global);
        Api::UI::UINode::Initialize(cx, global);
        Api::UI::UIAttribute::Initialize(cx, global);
        Api::UI::UIPopup::Initialize(cx, global);
        Api::UI::UIMenu::Initialize(cx, global);
        Api::UI::UIMenuItem::Initialize(cx, global);
        Api::UI::UIMenuBar::Initialize(cx, global);
    }

    void DisposeUIBindings()
    {
        // No-op placeholder for UI disposals
    }
}
