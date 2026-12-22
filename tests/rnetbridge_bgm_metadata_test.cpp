#include "../rnetbridge/main/ui_metadata.hpp"
#include <cassert>
#include <iostream>
using namespace rnetbridge;
class MemoryCan:public CanTransport {
public:void poll(int64_t)override{}bool connected()const override{return true;}
bool receive(CanFrame&)override{return false;}bool send(const CanFrame&)override{return true;}
};
int main(){
 UiMetadata ui(R"({"seating_family":"ics","ics_icon_order":{"32":1,"33":2},"axis_enabled":{"32":true,"33":false},"profiles":{"7":"BGM"},"modes":{"0":"Drive"},"softkeys":{"speed_step":20,"disabled":[false,false,false,false],"modes":{"0":[{"short":59,"long":255},{"short":199}]}}})");
 const auto cfg=ui.config();assert(cfg.axes[0]&&!cfg.axes[1]);assert(cfg.functions[0].count(59)&&!cfg.functions[0].count(199));
 MemoryCan bus;Bgm b(bus,cfg);auto text=ui.json(b,0);assert(text.size()<4096);
 auto json=cJSON_Parse(text.c_str());assert(json);
 auto backend=cJSON_GetObjectItemCaseSensitive(json,"backend");assert(std::string(backend->valuestring)=="rnetbridge");
 auto battery=cJSON_GetObjectItemCaseSensitive(cJSON_GetObjectItemCaseSensitive(json,"telemetry"),"battery_percent");assert(battery->valueint==-1);
 cJSON_Delete(json);
 UiMetadata missing("{}");for(bool axis:missing.config().axes)assert(!axis);
 std::cout<<"BGM metadata: backend marker, assignments, whitelist, unknown telemetry and bounded JSON passed\n";
}
