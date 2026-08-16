#include <list>
#include <sstream>
#include <yaml-cpp/yaml.h>
#include "config.h"

namespace server{

static void ListMember(const std::string& prefix,const YAML::Node& node,
                       std::list<std::pair<std::string,const YAML::Node>>& output){
    if(prefix.find_first_not_of("abcdefghijklmnopqrstuvwxyz._0123456789")!=std::string::npos){
        LOG_FMT_ERROR(LOGGER_ROOT,"Config invalid name: %s : %s",prefix,node);
        return;
    }
    output.emplace_back(prefix,node);
    if(node.IsMap()){
        for(auto& i:node){
            std::string name=i.first.as<std::string>();
            ListMember(prefix.empty() ? name:prefix+"."+name,i.second,output);
        }
    }
}

void Config::LoadYaml(const YAML::Node& root){
    std::list<std::pair<std::string,const YAML::Node>> nodes;
    ListMember("",root,nodes);

    for(auto& i:nodes){
        std::string key=i.first;
        if(key.empty()){
            continue;
        }
        std::transform(key.begin(),key.end(),key.begin(),[](unsigned char c){
            return static_cast<unsigned char>(std::tolower(c));
        });

        std::shared_ptr<ConfigVarBase> var=LookupBase(key);
        if(var){
            if(i.second.IsScalar()){
                var->fromstring(i.second.Scalar());
            }
            else{
                YAML::Emitter out;
                out<<i.second;
                var->fromstring(out.c_str());
            }
        }
    }
}

std::shared_ptr<ConfigVarBase> Config::LookupBase(const std::string& name){
    auto mp=GetMap();
    auto it=mp.find(name);
    return it==mp.end() ? nullptr:it->second;
}

std::map<std::string,std::shared_ptr<ConfigVarBase>>& Config::GetMap(){
    static std::map<std::string,std::shared_ptr<ConfigVarBase>> m_datas;
    return m_datas;
}
    
} // namespace server
