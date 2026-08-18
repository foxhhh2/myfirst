#pragma once

#include <iostream>
#include <charconv>
#include <functional>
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
#include "logdefine.h"

namespace server{

inline std::string NodetoStr(YAML::Node node){
    if(node.IsScalar()){
        return node.Scalar();
    }
    YAML::Emitter out;
    out<<node;
    return out.c_str();
}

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
    virtual bool fromstring(const std::string& val)=0;
    virtual std::string TypeName()const=0;
};

template<class T>
class BasicCast{
public:
    T operator()(const std::string& str){
        if constexpr(std::is_arithmetic_v<T>){
            T val;
            std::from_chars_result res=std::from_chars(str.data(),str.data()+str.size(),val);
            if(res.ptr!=str.data()+str.size()){
                throw std::invalid_argument("不是合法的数字字符串");
            }
            else{
                if(res.ec==std::errc::result_out_of_range){
                    throw std::range_error("数字太大了");
                }
                else{
                    return val;
                }
            }
        }
        else{
            throw std::invalid_argument("BasicCast 未定义的类型");
        }
    }
    std::string operator()(const T& val){
        try{
            return std::format("{}",val);
        }
        catch(const std::format_error& e){
            LOG_ERROR(LOGGER_ROOT)<<"格式错误: "<<e.what();
            return {};
        }
        catch(const std::bad_alloc& e){
            LOG_FATAL(LOGGER_ROOT)<<"内存分配: "<<e.what();
            exit(1);
        }
    }
};

// std::string 特化:两个方向都是 string->string,恒等映射,单函数即可,
// 避免与主模板里两个重载退化成同一签名而冲突。
template<>
class BasicCast<std::string>{
public:
    std::string operator()(const std::string& str){
        return str;
    }
};

template<class T>
class BasicCast<std::vector<T>>{
public:
    std::vector<T> operator()(const std::string& str){
        YAML::Node node=YAML::Load(str);
        std::vector<T> vec;
        for(const auto& i:node){
            vec.push_back(BasicCast<T>()(NodetoStr(i)));
        }
        return vec;
    }
    std::string operator()(const std::vector<T>& val){
        std::string ret("[");
        int n=val.size();
        for(int i=0;i<n;i++){
            ret+=BasicCast<T>()(val[i]);
            if(i!=n-1){
                ret+=", ";
            }
        }
        ret+=']';
        return ret;
    }
};

template<class T>
class BasicCast<std::list<T>>{
public:
    std::list<T> operator()(const std::string& str){
        YAML::Node node=YAML::Load(str);
        std::list<T> ls;
        for(const auto& i:node){
            ls.push_back(BasicCast<T>()(NodetoStr(i)));
        }
        return ls;
    }
    std::string operator()(const std::list<T>& val){
        std::string ret("[");
        int n=val.size();
        auto end=val.end(),preend=--end;
        end++;
        for(auto it=val.begin();it!=end;it++){
            ret+=BasicCast<T>()(*it);
            if(it!=preend){
                ret+=", ";
            }
        }
        ret+=']';
        return ret;
    }
};

template<class T>
class BasicCast<std::set<T>>{
public:
    std::set<T> operator()(const std::string& str){
        YAML::Node node=YAML::Load(str);
        std::set<T> st;
        for(const auto& i:node){
            st.emplace(BasicCast<T>()(NodetoStr(i)));
        }
        return st;
    }
    std::string operator()(const std::set<T>& val){
        std::string ret("[");
        auto end=val.end(),preend=--end;
        end++;
        for(auto it=val.begin();it!=end;it++){
            ret+=BasicCast<T>()(*it);
            if(it!=preend){
                ret+=", ";
            }
        }
        ret+=']';
        return ret;
    }
};

template<class T>
class BasicCast<std::unordered_set<T>>{
public:
    std::unordered_set<T> operator()(const std::string& str){
        YAML::Node node=YAML::Load(str);
        std::unordered_set<T> unst;
        for(const auto& i:node){
            unst.emplace(BasicCast<T>()(NodetoStr(i)));
        }
        return unst;
    }
    std::string operator()(const std::unordered_set<T>& val){
        std::string ret("[");
        auto end=val.end();
        int n=val.size(),cnt=1;
        for(auto it=val.begin();it!=end;it++,cnt++){
            ret+=BasicCast<T>()(*it);
            if(cnt!=n){
                ret+=", ";
            }
        }
        ret+=']';
        return ret;
    }
};

template<class T>
class BasicCast<std::map<std::string,T>>{
public:
    std::map<std::string,T> operator()(const std::string& str){
        YAML::Node node=YAML::Load(str);
        std::map<std::string,T> mp;
        for(const auto& i:node){
            mp.try_emplace(i.first.Scalar(),BasicCast<T>()(NodetoStr(i.second)));
        }
        return mp;
    }
    std::string operator()(const std::map<std::string,T>& val){
        std::string ret("{");
        auto end=val.end(),preend=--end;
        end++;
        for(auto it=val.begin();it!=end;it++){
            ret+=it->first;
            ret+=": ";
            ret+=BasicCast<T>()(it->second);
            if(it!=preend){
                ret+=", ";
            }
        }
        ret+='}';
        return ret;
    }
};

template<class T>
class BasicCast<std::unordered_map<std::string,T>>{
public:
    std::unordered_map<std::string,T> operator()(const std::string& str){
        YAML::Node node=YAML::Load(str);
        std::unordered_map<std::string,T> unmp;
        for(const auto& i:node){
            unmp.try_emplace(i.first.Scalar(),BasicCast<T>()(NodetoStr(i.second)));
        }
        return unmp;
    }
    std::string operator()(const std::unordered_map<std::string,T>& val){
        std::string ret("{");
        auto end=val.end();
        int n=val.size(),cnt=1;
        for(auto it=val.begin();it!=end;it++,cnt++){
            ret+=it->first;
            ret+=": ";
            ret+=BasicCast<T>()(it->second);
            if(cnt!=n){
                ret+=", ";
            }
        }
        ret+='}';
        return ret;
    }
};

//T operator()(const std::string&)
//std::string operator()(const T&)
template<class T>
class ConfigVar:public ConfigVarBase{
public:
    using on_change_cb=std::function<void(const T& old_val,const T& new_val)>;

private:
    T m_val;
    //变更回调函数
    std::unordered_map<uint64_t,on_change_cb> m_cbs;

public:
    ConfigVar(const std::string& name,const T& defalut_val,const std::string& description=""):ConfigVarBase(name,description),m_val(defalut_val){}

    std::string tostring()override{
        //return std::format("{}",m_val);
        return BasicCast<T>()(m_val);
    }

    bool fromstring(const std::string& val)override{
        try{
            //m_val=static_cast<T>(std::stoul(val));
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
        return m_val;
    }

    void setValue(const T& val){
        if(val==m_val){
            return;
        }
        for(auto& i:m_cbs){
            i.second(m_val,val);
        }
        m_val=val;
    }

    std::string TypeName()const override{
        return typeid(T).name();
    }

    void addListener(uint64_t id,on_change_cb cb){
        m_cbs[id]=cb;
    }

    void delListener(uint64_t id){
        m_cbs.erase(id);
    }

    void clearListener(){
        m_cbs.clear();
    }

    on_change_cb getListener(uint64_t id){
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
        auto mp=GetMap();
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
        if(name.find_first_not_of("abcdefghijklmnopqrstuvwxyz._0123456789")!=std::string::npos){
            LOG_FMT_ERROR(LOGGER_ROOT,"Lookup name invalid %s",name);
            throw std::invalid_argument(name.c_str());
        }

        std::shared_ptr<ConfigVar<T>> v=std::make_shared<ConfigVar<T>>(name,defalut_val,description);
        GetMap()[name]=v;
        return v;
    }

    template<class T>
    static std::shared_ptr<ConfigVar<T>> Lookup(const std::string& name){
        auto mp=GetMap();
        auto it=mp.find(name);
        if(it==mp.end()){
            return nullptr;
        }
        return std::dynamic_pointer_cast<ConfigVar<T>>(it->second);
    }

    static void LoadYaml(const YAML::Node& root);
    static std::shared_ptr<ConfigVarBase> LookupBase(const std::string& name);

    static std::map<std::string,std::shared_ptr<ConfigVarBase>>& GetMap();
};

}   //namespce server