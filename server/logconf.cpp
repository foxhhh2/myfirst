#include "logconf.h"

namespace server{

LogDefine BasicCast<LogDefine>::operator()(const std::string& str){
    const YAML::Node& node=YAML::Load(str);
    LogDefine lgd;
    lgd.log_name=node["name"].as<std::string>();
    if(node["level"]){
        lgd.level=fromString(node["level"].as<std::string>());
    }
    lgd.map_name=node["map_name"] ? node["map_name"].as<std::string>():lgd.log_name;

    for(const auto& j:node["appender"]){
        lgd.appenders.emplace_back();
        auto& back=lgd.appenders.back();
        std::string type=j["type"].as<std::string>();
        if(type=="FileAppender"){
            back.type=2;
            back.file=j["path"] ? j["path"].as<std::string>():DEFALUT_PATH;
        }
        else if(type=="StdoutAppender"){
            lgd.appenders.back().type=1;
        }
        else{
            lgd.appenders.pop_back();
            continue;
        }
        if(j["level"]){
            lgd.appenders.back().level=fromString(j["level"].as<std::string>());
        }
        if(j["format"]){
            lgd.appenders.back().format=j["format"].as<std::string>();
        }
    }
    return lgd;
}
std::string BasicCast<LogDefine>::operator()(const LogDefine& lgd){
    std::string ret("{");
    ((ret+="name: ")+=lgd.log_name)+=", ";
    ((ret+="level: ")+=ToString(lgd.level))+=", appender: [";
    auto end=lgd.appenders.end();
    int n=lgd.appenders.size(),cnt=1;
    for(auto it=lgd.appenders.begin();it!=end;it++,cnt++){
        if(it->type==0){
            continue;
        }
        (ret+="{type: ")+=it->type==1 ? "StdoutAppender, ":"FileAppender, ";
        ((ret+="level: ")+=ToString(it->level))+=", ";
        (ret+="format: ")+=it->format;
        if(it->type==2){
            (ret+=", path: ")+=it->file;
        }
        ret+='}';
        if(cnt!=n){
            ret+=", ";
        }
    }
    ret+="]}";
    return ret;
}

LogIniter::LogIniter(){
    g_log_define->addListener(0xf1e231,[](const std::set<LogDefine>& old_val,const std::set<LogDefine>& new_val){
        for(auto& i:new_val){
            auto it=old_val.find(i);
            std::shared_ptr<Logger> logger=LOGGER(i.map_name);
            logger->setLevel(i.level);
            logger->clearAppenders();
            for(auto& j:i.appenders){
                std::shared_ptr<LogAppender> appender;
                if(j.type==1){
                    appender=std::make_shared<StdoutAppender>(j.level,j.format);
                }
                else if(j.type==2){
                    appender=std::make_shared<FileAppender>(j.level,j.file,j.format);
                }
                else{
                    continue;
                }
                logger->addAppender(appender);
            }
            Log::GetInstance().enmap(i.map_name,logger);
        }
        for(auto& i:old_val){
            auto it=new_val.find(i);
            if(it==new_val.end()){
                //删除
                auto logger=LOGGER(i.log_name);
                logger->setLevel(LogLevel::OFF);
                logger->clearAppenders();
            }
        }
    });
}

} // namespace server
