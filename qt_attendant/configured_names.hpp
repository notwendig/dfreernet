#pragma once
#include <QJsonObject>
#include <QMap>
#include <QString>
namespace attendant {
class ConfiguredNames {
public:
    bool load(const QJsonObject &object) {
        const auto schema=object.value("schema");
        if(schema!=QJsonValue(1)&&schema!=QJsonValue(2))return false;
        QMap<int,QString> modes,profiles,axes;
        auto read=[&](const char *key,int first,int last,QMap<int,QString> &out) {
            if(!object.value(key).isObject())return false;
            const auto map=object.value(key).toObject();if(map.size()>last-first+1)return false;
            for(auto it=map.begin();it!=map.end();++it) {
                bool ok=false;const int index=it.key().toInt(&ok);
                if(!ok||index<first||index>last||QString::number(index)!=it.key()||!it.value().isString())return false;
                const auto name=it.value().toString().simplified();if(name.isEmpty()||name.size()>96)return false;
                out.insert(index,name);
            }
            return true;
        };
        if(!read("modes",0,7,modes)||!read("profiles",0,7,profiles)||!read("axes",0x20,0x2f,axes))return false;
        QJsonObject displays;
        if(schema==QJsonValue(2)||object.contains("axis_displays")) {
            if(!object.value("axis_displays").isObject())return false;
            displays=object.value("axis_displays").toObject();
            if(displays.size()>16)return false;
            for(auto it=displays.begin();it!=displays.end();++it) {
                bool ok=false;const auto code=it.key().toInt(&ok);const auto v=it.value();
                if(!ok||code<32||code>47||QString::number(code)!=it.key()||!v.isDouble()||v.toDouble()!=v.toInt(-1)||v.toInt(-1)<0||v.toInt(-1)>63)return false;
            }
        }
        const bool ics=object.value("seating_family").toString()=="ics";
        QJsonObject availability,order;
        if(ics) {
            if(!object.value("ics_icon_order").isObject())return false;
            order=object.value("ics_icon_order").toObject();if(order.size()>16)return false;
            for(auto it=order.begin();it!=order.end();++it) {
                bool ok=false;const int code=it.key().toInt(&ok);const auto v=it.value();
                if(!ok||code<32||code>47||it.key()!=QString::number(code)||!v.isDouble()||v.toDouble()!=v.toInt(-1)||v.toInt(-1)<0||v.toInt(-1)>16)return false;
                availability.insert(it.key(),v.toInt()>0);
            }
            // ICS order positions are never interpreted as picture masks.
            displays={};
        }
        if(object.contains("axis_enabled")) {
            if(!object.value("axis_enabled").isObject())return false;
            const auto enabled=object.value("axis_enabled").toObject();
            if(enabled.size()>16)return false;
            for(auto it=enabled.begin();it!=enabled.end();++it) {
                bool ok=false;const int code=it.key().toInt(&ok);
                if(!ok||code<32||code>47||it.key()!=QString::number(code)||!it.value().isBool())return false;
            }
            if(ics&&!enabled.isEmpty())for(auto it=availability.begin();it!=availability.end();++it)
                it.value()=it.value().toBool()&&enabled.value(it.key()).toBool();
            // An explicit assignment map must confirm the same family's axis.
            if(!enabled.isEmpty())for(auto it=displays.begin();it!=displays.end();++it)
                if(!enabled.value(it.key()).toBool())it.value()=0;
        }
        if(!ics)for(auto it=displays.begin();it!=displays.end();++it)availability.insert(it.key(),it.value().toInt()>0);
        modes_=modes;profiles_=profiles;axes_=axes;displays_=displays;availability_=availability;order_=order;ics_=ics;loaded_=true;return true;
    }
    QString mode(int oneBased) const {return modes_.value(oneBased-1);}
    QString profile(int oneBased) const {return profiles_.value(oneBased-1);}
    QString axis(unsigned code) const {return axes_.value(int(code));}
    QJsonObject axisDisplays() const {return displays_;}
    QJsonObject availability() const {return availability_;}
    QJsonObject iconOrder() const {return order_;}
    bool ics() const {return ics_;}
    bool loaded() const {return loaded_;}
private:
    QMap<int,QString> modes_,profiles_,axes_;
    QJsonObject displays_,availability_,order_;
    bool loaded_=false,ics_=false;
};
}
