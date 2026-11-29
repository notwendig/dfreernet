// Exercise the configuration helper with a fake transport, never SocketCAN.
#define main configuration_helper_main
#include "config_read.cpp"
#undef main
#include <QCoreApplication>
#include <QTemporaryDir>
#include <sstream>

namespace {
enum class Scenario { Sparse, Silent, TransferTimeout, TransportError };
Scenario scenario;
std::vector<rnet::CanFrame> requests;
struct FakeTransport : rnet::CanTransport {
    rnet::CanFrame pending;
    void send(const rnet::CanFrame &frame) override {
        requests.push_back(frame);pending=frame;
    }
    bool receive(rnet::CanFrame &frame,unsigned) override {
        if(scenario==Scenario::TransportError)throw std::runtime_error("fake interface lost");
        unsigned node=pending.data.at(0)&15;
        unsigned tc=pending.data[0]&0xf0,odi=pending.data[1];
        if(scenario==Scenario::Silent || node!=3)throw rnet::CanResponseTimeout();
        if(scenario==Scenario::TransferTimeout && tc==0x20 && pending.data[4]==0x1f)
            throw rnet::CanResponseTimeout();
        frame={0x790+node,{std::uint8_t(tc==0x40?0x2f:0x4f),std::uint8_t(odi),0,0,0,0,0,0}};
        return true;
    }
};
struct Result {int code;std::string out,error;};
Result run(const std::filesystem::path &directory,Scenario selected,const std::string &mode) {
    scenario=selected;requests.clear();cancelled=false;
    std::string program="rnet_config_read",interface="fake-offline",destination=directory.string(),operation=mode;
    char *args[]={program.data(),interface.data(),destination.data(),operation.data()};
    std::ostringstream output,errors;
    auto *oldOut=std::cout.rdbuf(output.rdbuf());auto *oldErr=std::cerr.rdbuf(errors.rdbuf());
    int code=configuration_helper_main(4,args);
    std::cout.rdbuf(oldOut);std::cerr.rdbuf(oldErr);
    return {code,output.str(),errors.str()};
}
void require(bool condition,const char *message) {
    if(!condition)throw std::runtime_error(message);
}
}
namespace rnet {
std::unique_ptr<CanTransport> open_stdio_read_transport(const std::filesystem::path &) {
    throw std::runtime_error("Unexpected pipe transport in discovery test");
}
std::unique_ptr<CanTransport> open_can_read_transport(const std::string &interface,const std::filesystem::path &) {
    require(interface=="fake-offline","Test attempted a hardware interface");
    return std::make_unique<FakeTransport>();
}
}
int main(int argc,char **argv) {
    QCoreApplication app(argc,argv);
    try {
        QTemporaryDir temporary;require(temporary.isValid(),"Cannot create temporary directory");
        std::filesystem::path root=temporary.path().toStdString();
        auto sparse=run(root/"sparse",Scenario::Sparse,"inspect");
        require(sparse.code==0 && sparse.out.find("REPOSITORY node=3 owner_status=0")!=std::string::npos,
                "An absent early slot hid the later repository");
        require(requests.size()==4,"Sparse discovery did not probe every slot exactly once");
        for(unsigned node=0;node<4;++node)
            require(requests[node].id==0x78f && requests[node].data==rnet::Bytes({std::uint8_t(0x40|node),0x80,0,0,0,0,0,0}),
                    "Discovery sent more than a repository-status read");
        std::ifstream manifest(root/"sparse/manifest.csv");
        std::string text((std::istreambuf_iterator<char>(manifest)),{});
        require(text.find("0,0,0,0,no_response,0")!=std::string::npos,"Missing slot absent from manifest");
        auto silent=run(root/"silent",Scenario::Silent,"read");
        require(silent.code!=0 && silent.error.find("No configuration files received")!=std::string::npos && requests.size()==4,
                "All-silent discovery reported a successful configuration read");
        auto transfer=run(root/"transfer",Scenario::TransferTimeout,"read");
        require(transfer.code!=0 && transfer.error.find("CAN response timed out")!=std::string::npos,
                "A session timeout was incorrectly skipped as an absent node");
        require(requests.size()==6 && requests.back().data==rnet::Bytes({0x23,0x80,0,0,0,0,0,0}),
                "Timed-out acquisition did not perform its existing release cleanup");
        auto lost=run(root/"lost",Scenario::TransportError,"inspect");
        require(lost.code!=0 && lost.error.find("fake interface lost")!=std::string::npos && requests.size()==1,
                "A transport fault was ignored during discovery");
        std::cout<<"PASS: sparse slots, absent-node manifest, all-silent failure, session-timeout cleanup and transport-fault failure; no CAN sockets\n";
        return 0;
    } catch(const std::exception &error) {std::cerr<<error.what()<<'\n';return 1;}
}
