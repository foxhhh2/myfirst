#pragma once

#include <iostream>
#include <charconv>
#include <functional>
#include <shared_mutex>
#include <vector>
#include <set>
#include <unordered_map>
#include <unordered_set>
#include <list>
#include <map>
#include <format>
#include <algorithm>
#include <type_traits>
#include <cctype>
#include <yaml-cpp/yaml.h>
#include "server/logdefine.h"

namespace fox{

class ConfigVarBase{
protected:
    std::string m_name;
    std::string m_description;

public:
    ConfigVarBase(const std::string& name,const std::string& description):m_description(description){
        m_name.resize(name.size());
        std::transform(name.begin(),name.end(),m_name.begin(),[](unsigned char c){
            return static_cast<unsigned char>(std::tolower(c));
        });
    }
    virtual ~ConfigVarBase()=default;

    const std::string& getName(){
        return m_name;
    }

    const std::string& getDescription(){
        return m_description;
    }

    virtual std::string tostring()=0;
    virtual bool fromstring(const YAML::Node& val)=0;
    virtual std::string TypeName()const=0;
};

template<class T>
class BasicCast{
public:
    T operator()(const YAML::Node& node){
        if(node.IsMap()){
            for(const auto& i:node){
                if(i.second.IsScalar()){
                    return i.second.as<T>();
                }
            }
        }
        else{
            throw YAML::TypedBadConversion<T>(node.Mark());
        }
    }
    YAML::Node operator()(const T& val){
        YAML::Node node;
        node=val;
        return node;
    }
};

template<class T>
class BasicCast<std::vector<T>>{
public:
    std::vector<T> operator()(const YAML::Node& node){
        if(node.IsSequence()){
            std::vector<T> vec;
            for(const auto& i:node){
                vec.push_back(BasicCast<T>()(i));
            }
            return vec;
        }
        else{
            throw YAML::TypedBadConversion<std::vector<T>>(node.Mark());
        }
    }
    YAML::Node operator()(const std::vector<T>& val){
        YAML::Node node(YAML::NodeType::Sequence);
        for(auto& i:val){
            node.push_back(BasicCast<T>()(i));
        }
        return node;
    }
};

template<class T>
class BasicCast<std::list<T>>{
public:
    std::list<T> operator()(const YAML::Node& node){
        if(node.IsSequence()){
            std::list<T> ls;
            for(const auto& i:node){
                ls.push_back(BasicCast<T>()(i));
            }
            return ls;
        }
        else{
            throw YAML::TypedBadConversion<std::list<T>>(node.Mark());
        }
    }
    YAML::Node operator()(const std::list<T>& val){
        YAML::Node node(YAML::NodeType::Sequence);
        for(auto& i:val){
            node.push_back(BasicCast<T>()(i));
        }
        return node;
    }
};

template<class T>
class BasicCast<std::set<T>>{
public:
    std::set<T> operator()(const YAML::Node& node){
        if(node.IsSequence()){
            std::set<T> st;
            for(const auto& i:node){
                st.emplace(BasicCast<T>()(i));
            }
            return st;
        }
        else{
            throw YAML::TypedBadConversion<std::set<T>>(node.Mark());
        }
    }
    YAML::Node operator()(const std::set<T>& val){
        YAML::Node node;
        for(auto& i:val){
            node.push_back(BasicCast<T>()(i));
        }
        return node;
    }
};

template<class T>
class BasicCast<std::unordered_set<T>>{
public:
    std::unordered_set<T> operator()(const YAML::Node& node){
        if(node.IsSequence()){
            std::unordered_set<T> unst;
            for(const auto& i:node){
                unst.emplace(BasicCast<T>()(i));
            }
            return unst;
        }
        else{
            throw YAML::TypedBadConversion<std::unordered_set<T>>(node.Mark());
        }
    }
    YAML::Node operator()(const std::unordered_set<T>& val){
        YAML::Node node(YAML::NodeType::Sequence);
        for(auto& i:val){
            node.push_back(BasicCast<T>()(i));
        }
        return node;
    }
};

template<class T>
class BasicCast<std::map<std::string,T>>{
public:
    std::map<std::string,T> operator()(const YAML::Node& node){
        if(node.IsMap()){
            std::map<std::string,T> mp;
            for(const auto& i:node){
                mp.try_emplace(i.first.Scalar(),BasicCast<T>()(i.second));
            }
            return mp;
        }
        else{
            throw YAML::TypedBadConversion<std::map<std::string,T>>(node.Mark());
        }
    }
    YAML::Node operator()(const std::map<std::string,T>& val){
        YAML::Node node(YAML::NodeType::Map);
        for(auto& i:val){
            node[i.first]=BasicCast<T>()(i.secoond);
        }
        return node;
    }
};

template<class T>
class BasicCast<std::unordered_map<std::string,T>>{
public:
    std::unordered_map<std::string,T> operator()(const YAML::Node& node){
        if(node.IsMap()){
            std::unordered_map<std::string,T> unmp;
            for(const auto& i:node){
                unmp.try_emplace(i.first.Scalar(),BasicCast<T>()(i.second));
            }
            return unmp;
        }
        else{
            throw YAML::TypedBadConversion<std::unordered_map<std::string,T>>(node.Mark());
        }
    }
    YAML::Node operator()(const std::unordered_map<std::string,T>& val){
        YAML::Node node(YAML::NodeType::Map);
        for(auto& i:val){
            node[i.first]=BasicCast<T>()(i.secoond);
        }
        return node;
    }
};

//T operator()(const std::string&)
//std::string operator()(const T&)
template<class T>
class ConfigVar:public ConfigVarBase{
public:
    using on_change_cb=std::function<void(const T& old_val,const T& new_val)>;

private:
    mutable std::shared_mutex m_sh_mtx;
    T m_val;
    //变更回调函数
    std::unordered_map<uint64_t,on_change_cb> m_cbs;

public:
    ConfigVar(const std::string& name,const T& defalut_val,const std::string& description=""):ConfigVarBase(name,description),m_val(defalut_val){}

    std::string tostring()override{
        std::shared_lock<std::shared_mutex> sh_lock(m_sh_mtx);
        YAML::Node n=BasicCast<T>()(m_val);
        YAML::Node node;
        node[m_name]=n;
        YAML::Emitter out;
        out<<node;
        return out.c_str();
    }

    bool fromstring(const YAML::Node& val)override{
        try{
            setValue(BasicCast<T>()(val));
        }
        catch(const std::out_of_range& e){
            LOG_ERROR(LOGGER_ROOT)<<"数字越界: "<<e.what();
            return false;
        }
        catch(const std::invalid_argument& e){
            LOG_ERROR(LOGGER_ROOT)<<e.what();
            return false;
        }
        return true;
    }

    const T& getValue()const{
        std::shared_lock<std::shared_mutex> sh_lock(m_sh_mtx);
        return m_val;
    }

    void setValue(const T& val){
        {
            std::shared_lock<std::shared_mutex> sh_lock(m_sh_mtx);
            if(val==m_val){
                return;
            }
            for(auto& i:m_cbs){
                i.second(m_val,val);
            }
        }
        std::unique_lock<std::shared_mutex> uq_lock(m_sh_mtx);
        m_val=val;
    }

    std::string TypeName()const override{
        return typeid(T).name();
    }

    uint64_t addListener(on_change_cb cb){
        static uint64_t id=0;
        std::unique_lock<std::shared_mutex> uq_lock(m_sh_mtx);
        m_cbs[id]=cb;
        return id++;
    }

    void delListener(uint64_t id){
        std::unique_lock<std::shared_mutex> uq_lock(m_sh_mtx);
        m_cbs.erase(id);
    }

    void clearListener(){
        std::unique_lock<std::shared_mutex> uq_lock(m_sh_mtx);
        m_cbs.clear();
    }

    on_change_cb getListener(uint64_t id){
        std::shared_lock<std::shared_mutex> sh_lock(m_sh_mtx);
        auto it=m_cbs.find(id);
        if(it!=m_cbs.end()){
            return *it;
        }
        return nullptr;
    }
};

class Config{
private:

public:
    template<class T>
    static std::shared_ptr<ConfigVar<T>> Lookup(const std::string& name,const T& defalut_val,const std::string& description=""){
        {
            std::shared_lock<std::shared_mutex> sh_lock(GetMutex());
            auto& mp=GetMap();
            auto it=mp.find(name);
            if(it!=mp.end()){
                auto temp=std::dynamic_pointer_cast<ConfigVar<T>>(it->second);
                if(temp){
                    LOG_FMT_INFO(LOGGER_ROOT,"Lookup name=%s exists",name.c_str());
                    return temp;
                }
                else{
                    LOG_FMT_ERROR(LOGGER_ROOT,"Lookup name=%s exists but type not %s, real type=%s",name.c_str(),typeid(T).name(),it->second->TypeName().c_str());
                    return nullptr;
                }
            }
        }
        if(name.find_first_not_of("abcdefghijklmnopqrstuvwxyz._0123456789")!=std::string::npos){
            LOG_FMT_ERROR(LOGGER_ROOT,"Lookup name invalid %s",name);
            throw std::invalid_argument(name.c_str());
        }

        std::unique_lock<std::shared_mutex> uq_lock(GetMutex());
        std::shared_ptr<ConfigVar<T>> v=std::make_shared<ConfigVar<T>>(name,defalut_val,description);
        GetMap()[name]=v;
        return v;
    }

    template<class T>
    static std::shared_ptr<ConfigVar<T>> Lookup(const std::string& name){
        std::shared_lock<std::shared_mutex> sh_lock(GetMutex());
        auto& mp=GetMap();
        auto it=mp.find(name);
        if(it==mp.end()){
            return nullptr;
        }
        return std::dynamic_pointer_cast<ConfigVar<T>>(it->second);
    }

    static void LoadYaml(const YAML::Node& root);
    static std::shared_ptr<ConfigVarBase> LookupBase(const std::string& name);

    static std::map<std::string,std::shared_ptr<ConfigVarBase>>& GetMap();
    static std::shared_mutex& GetMutex();
};

}   //namespce fox