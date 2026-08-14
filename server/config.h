#pragma once

#include <iostream>
#include <concepts>
#include <charconv>
#include <map>
#include "log.h"

namespace server{

class ConfigVarBase{
protected:
    std::string m_name;
    std::string m_description;

public:
    typedef std::shared_ptr<ConfigVarBase> ptr;
    ConfigVarBase(const std::string& name,const std::string& description):m_name(name),m_description(description){}
    virtual ~ConfigVarBase()=default;

    const std::string& getName(){
        return m_name;
    }

    const std::string& getDescription(){
        return m_description;
    }

    virtual std::string tostring()=0;
    virtual bool fromstring(const std::string& val)=0;
};

template<class T> requires std::integral<T>
class ConfigVar:public ConfigVarBase{
private:
    T m_val;

public:
    typedef std::shared_ptr<ConfigVar> ptr;
    ConfigVar(const std::string& name,const T& defalut_val,const std::string& description=""):ConfigVarBase(name,description),m_val(defalut_val){}

    std::string tostring()override{
        return std::to_string(m_val);
    }

    bool fromstring(const std::string& val)override{
        try{
            m_val=static_cast<T>(std::stol(val));
        }
        catch(const std::out_of_range& e){
            std::cerr<<"数字越界"<<std::endl;
            return false;
        }
        catch(const std::invalid_argument& e){
            std::cerr<<"无效数字"<<std::endl;
            return false;
        }
        return true;
    }

    const T& getValue()const{
        return m_val;
    }

    void setValue(const T& val){
        m_val=val;
    }
};

class Config{
private:
    static std::map<std::string,ConfigVarBase::ptr> m_datas;

public:
    template<class T>
    static typename ConfigVar<T>::ptr Lookup(const std::string& name,const T& defalut_val,const std::string& description=""){
        auto temp=Lookup<T>(name);
        if(temp!=nullptr){
            LOG_FMT_INFO(LOG_ROOT,"Lookup name=%s exists",name);
            return temp;
        }
        if(name.find_first_not_of("abcdefghijklmnopqrstuvwxyzABCDEFGHIJKLMNOPQRSTUVWXYZ._0123456789")!=std::string::npos){
            LOG_FMT_ERROR(LOG_ROOT,"Lookup name invalid %s",name);
            throw std::invalid_argument(name.c_str());
        }

        typename ConfigVar<T>::ptr v=std::make_shared<ConfigVar<T>>(name,defalut_val,description);
        m_datas[name]=v;
        return v;
    }

    template<class T>
    static typename ConfigVar<T>::ptr Lookup(const std::string& name){
        auto it=m_datas.find(name);
        if(it==m_datas.end()){
            return nullptr;
        }
        return std::dynamic_pointer_cast<ConfigVar<T>>(it->second);
    }
};

}   //namespce server