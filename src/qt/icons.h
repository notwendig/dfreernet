/**
 * @file icons.h
 * @brief Icons operations.
 */
#pragma once
#include "../catalog/ParameterCatalog.h"
#include "../catalog/ParameterDefinition.h"
#include "../catalog/PredefinedEditor.h"
#include "../catalog/StorageGroup.h"
#include "../catalog/StorageItem.h"
#include "../catalog/StorageMap.h"
#include "../catalog/StorageSection.h"
#include <QIcon>
#include <QString>

namespace rnet::qt {
/** @brief Supported states or choices for icon. */
enum class Icon {
    /** @brief None state or value. */ None,
    /** @brief App state or value. */ App,
    /** @brief Read state or value. */ Read,
    /** @brief Write state or value. */ Write,
    /** @brief Folder state or value. */ Folder,
    /** @brief Save state or value. */ Save,
    /** @brief Save as state or value. */ SaveAs,
    /** @brief Undo state or value. */ Undo,
    /** @brief Edit state or value. */ Edit,
    /** @brief Search state or value. */ Search,
    /** @brief Monitor state or value. */ Monitor,
    /** @brief Identity state or value. */ Identity,
    /** @brief Usb state or value. */ Usb,
    /** @brief Export state or value. */ Export,
    /** @brief Check state or value. */ Check,
    /** @brief Key state or value. */ Key,
    /** @brief Info state or value. */ Info,
    /** @brief Catalog state or value. */ Catalog,
    /** @brief Files state or value. */ Files,
    /** @brief Text state or value. */ Text,
    /** @brief Number state or value. */ Number,
    /** @brief Toggle state or value. */ Toggle,
    /** @brief Choice state or value. */ Choice,
    /** @brief Bits state or value. */ Bits,
    /** @brief Settings state or value. */ Settings,
    /** @brief Battery state or value. */ Battery,
    /** @brief Joystick state or value. */ Joystick,
    /** @brief Motor state or value. */ Motor,
    /** @brief Seating state or value. */ Seating,
    /** @brief Light state or value. */ Light,
    /** @brief Bluetooth state or value. */ Bluetooth,
    /** @brief Profiles state or value. */ Profiles,
    /** @brief Shield state or value. */ Shield,
    /** @brief Signal state or value. */ Signal,
    /** @brief Wheel state or value. */ Wheel,
    /** @brief Stop state or value. */ Stop,
    /** @brief Branch state or value. */ Branch,
    /** @brief Tools state or value. */ Tools,
    /** @brief Mouse state or value. */ Mouse,
    /** @brief Clock state or value. */ Clock
};
/**
 * @brief Returns the ui icon value.
 * @param icon Icon supplied by the caller.
 * @return The ui icon result.
 */
QIcon uiIcon(Icon icon);
/**
 * @brief Returns the action icon value.
 * @param command Command supplied by the caller.
 * @return The action icon result.
 */
Icon actionIcon(unsigned command);
/**
 * @brief Returns the group icon value.
 * @param path Input or destination filesystem path.
 * @return The group icon result.
 */
Icon groupIcon(const QString &path);
/**
 * @brief Returns the parameter icon value.
 * @param p P supplied by the caller.
 * @param catalog Catalog supplied by the caller.
 * @return The parameter icon result.
 */
Icon parameterIcon(const ParameterDefinition &p, const ParameterCatalog &catalog);
} // namespace rnet::qt
