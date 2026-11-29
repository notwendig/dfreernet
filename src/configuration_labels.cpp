#include "configuration_labels.hpp"
#include <QString>
namespace rnet {
QJsonObject configuration_labels(const std::vector<DocumentValue> &values,const ParameterCatalog &catalog) {
    QJsonObject modes,profiles,axes,displays[3],enabled[3],icsOrder,icsEnabled,icsTypes;
    struct IcsAxis {const char16_t *name;unsigned code;};
    // Protocol identifiers only: availability and order come from the document.
    const IcsAxis icsAxes[]={
        {u"ICS_ELEVATOR",0x20},{u"ICS_RECLINE",0x21},{u"ICS_TILT",0x22},{u"ICS_LEGREST",0x23},
        {u"ICS_REC_MEM_1",0x24},{u"ICS_REC_MEM_2",0x25},{u"ICS_REC_MEM_3",0x26},
        {u"ICS_SAV_MEM_1",0x27},{u"ICS_SAV_MEM_2",0x28},{u"ICS_SAV_MEM_3",0x29},
        {u"ICS_STAND_A_AXIS_11",0x2a},{u"ICS_STAND_B_AXIS_12",0x2b},
        {u"ICS_AXIS_13",0x2c},{u"ICS_AXIS_14",0x2d},{u"ICS_AXIS_15",0x2e},{u"ICS_AXIS_16",0x2f}};
    const IcsAxis icsTypeAxes[]={{u"ICS_ELEVATOR_TYPE",0x20},{u"ICS_RECLINE_TYPE",0x21},
        {u"ICS_TILT_TYPE",0x22},{u"ICS_LEGREST_TYPE",0x23},{u"ICS_OPT1_TYPE",0x2c},
        {u"ICS_OPT2_TYPE",0x2d},{u"ICS_OPT3_TYPE",0x2e},{u"ICS_OPT4_TYPE",0x2f}};
    for(const auto &value:values) {
        const auto definition=catalog.parameters.find(value.parameter);
        if(definition==catalog.parameters.end())continue;
        const auto &name=definition->second.texts[1];
        if(value.numeric) {
            bool ics=false;
            if(value.group==0)for(const auto &axis:icsTypeAxes)if(name==axis.name) {
                if(value.number<0||value.number>7)throw std::runtime_error("Unknown configured ICS available-function type");
                const auto key=QString::number(axis.code);
                if(icsTypes.contains(key)&&icsTypes.value(key).toInt()!=value.number)throw std::runtime_error("Conflicting ICS available-function types");
                icsTypes.insert(key,int(value.number));ics=true;break;
            }
            if(ics)continue;
            if(value.group==0)for(const auto &axis:icsAxes)if(name==axis.name) {
                if(value.number<0||value.number>16)throw std::runtime_error("Invalid configured ICS seat icon order");
                const auto key=QString::number(axis.code);
                if(icsOrder.contains(key)&&icsOrder.value(key).toInt()!=value.number)throw std::runtime_error("Conflicting configured ICS seat icon order");
                icsOrder.insert(key,int(value.number));icsEnabled.insert(key,value.number!=0);
                ics=true;break;
            }
            if(ics)continue;
            const int enableFamily=name==u"AXIS_CHANNEL"?0:name==u"SM_AXIS_ENABLED"?1:name==u"CXSM_AXIS_CHANNEL"?2:-1;
            if(enableFamily>=0&&value.group==0&&value.element<16) {
                const int maximum=enableFamily==0?63:enableFamily==1?1:255;
                if(value.number<0||value.number>maximum)throw std::runtime_error("Invalid configured seat axis assignment");
                auto &map=enabled[enableFamily];const auto key=QString::number(0x20+value.element);
                const bool active=value.number!=0;
                if(map.contains(key)&&map.value(key).toBool()!=active)throw std::runtime_error("Conflicting configured seat axis assignments");
                map.insert(key,active);continue;
            }
            const int family=name==u"AXIS_DISPLAY"?0:name==u"SM_AXIS_DISPLAY"?1:name==u"CXSM_AXIS_DISPLAY"?2:-1;
            if(family<0||value.group!=0||value.element>=16)continue;
            if(value.number<0||value.number>63)throw std::runtime_error("Invalid configured seat graphic");
            auto &map=displays[family];const auto key=QString::number(0x20+value.element);
            if(map.contains(key)&&map.value(key).toInt()!=value.number)throw std::runtime_error("Conflicting configured seat graphics");
            map.insert(key,int(value.number));continue;
        }
        QJsonObject *target=nullptr;unsigned index=0;
        if(name==u"MODE_NAME"&&value.group==0&&value.element<8){target=&modes;index=value.element;}
        else if(name==u"PROFILE_NAME"&&value.group==1&&value.profile<8){target=&profiles;index=value.profile;}
        else if(name==u"AXIS_NAME"&&value.group==0&&value.element<16){target=&axes;index=0x20+value.element;}
        if(!target)continue;
        auto label=QString::fromStdU16String(value.text).simplified();
        if(label.isEmpty())continue;
        if(label.size()>96)throw std::runtime_error("Configured display name exceeds supported length");
        const auto key=QString::number(index);
        if(target->contains(key)&&target->value(key).toString()!=label)throw std::runtime_error("Conflicting configured display names");
        target->insert(key,label);
    }
    // A configured ICS icon table takes precedence over unrelated ISM/SM
    // repository templates. Never apply their channel map to ICS selectors.
    if(!icsOrder.isEmpty()) {
        // Available Functions: None=0, manual=1, motorized types=2..7.
        // A display-order position alone does not enable a missing/manual axis.
        for(auto it=icsTypes.begin();it!=icsTypes.end();++it)if(it.value().toInt()<2)icsEnabled.insert(it.key(),false);
        return {{"schema",2},{"modes",modes},{"profiles",profiles},{"axes",axes},
            {"seating_family","ics"},{"axis_displays",QJsonObject()},{"axis_enabled",icsEnabled},
            {"ics_icon_order",icsOrder},{"ics_function_types",icsTypes}};
    }
    // Use one module family, never combine unrelated masks for an axis.
    const int family=!displays[0].isEmpty()?0:!displays[1].isEmpty()?1:2;
    return {{"schema",2},{"modes",modes},{"profiles",profiles},{"axes",axes},{"seating_family",family==0?"ism":family==1?"sm":"cxsm"},
        {"axis_displays",displays[family]},{"axis_enabled",enabled[family]}};
}
QJsonObject configuration_labels(const RnetDocument &document,const ParameterCatalog &catalog) {
    std::vector<std::string> warnings;
    return configuration_labels(read_values(document,catalog,&warnings),catalog);
}
}
