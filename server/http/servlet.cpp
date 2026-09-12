#include <fnmatch.h>
#include "server/http/servlet.h"

namespace fox{
namespace http{

//========================== FunctionServelt =================================
FunctionServlet::FunctionServlet(callback cb):Servlet("FuncionServlet"),m_cb(cb){}

int32_t FunctionServlet::handle(std::shared_ptr<HttpRequest> requst,
    std::shared_ptr<HttpResponse>& response,std::shared_ptr<HttpSession> session){
    return m_cb(requst,response,session);
}

//=========================== ServletDispatch ==================================
ServletDispatch::ServletDispatch():Servlet("ServletDispatch"),m_default(std::make_shared<NotFoundServlet>()){}

int32_t ServletDispatch::handle(std::shared_ptr<HttpRequest> requst,
    std::shared_ptr<HttpResponse>& response,std::shared_ptr<HttpSession> session){
    auto slt=get_matched_servlet(requst->path());
    if(slt){
        return slt->handle(requst,response,session);
    }
    return 0;
}

void ServletDispatch::add_servlet(const std::string& url,std::shared_ptr<Servlet> slt){
    m_datas[url]=slt;
}

void ServletDispatch::add_servlet(const std::string& url,FunctionServlet::callback cb){
    m_datas[url]=std::make_shared<FunctionServlet>(cb);
}

void ServletDispatch::add_glob_servlet(const std::string& url,std::shared_ptr<Servlet> slt){
    for(auto& i:m_globs){
        if(i.first==url){
            i.second=slt;
            return;
        }
    }
    m_globs.emplace_back(url,slt);
}

void ServletDispatch::add_glob_servlet(const std::string& url,FunctionServlet::callback cb){
    for(auto& i:m_globs){
        if(i.first==url){
            i.second=std::make_shared<FunctionServlet>(cb);
            return;
        }
    }
    m_globs.emplace_back(url,std::make_shared<FunctionServlet>(cb));
}

void ServletDispatch::del_servlet(const std::string& url){
    m_datas.erase(url);
}

void ServletDispatch::del_glob_servlet(const std::string& url){
    for(auto it=m_globs.begin();it!=m_globs.end();it++){
        if(it->first==url){
            m_globs.erase(it);
            return;
        }
    }
}

std::shared_ptr<Servlet> ServletDispatch::get_servlet(const std::string& url){
    auto it=m_datas.find(url);
    if(it!=m_datas.end()){
        return it->second;
    }
    return nullptr;
}

std::shared_ptr<Servlet> ServletDispatch::get_glob_servlet(const std::string& url){
    for(auto& i:m_globs){
        if(i.first==url){
            return i.second;
        }
    }
    return nullptr;
}

std::shared_ptr<Servlet> ServletDispatch::get_matched_servlet(const std::string& url){
    auto it=m_datas.find(url);
    if(it!=m_datas.end()){
        return it->second;
    }
    for(auto& i:m_globs){
        if(!fnmatch(i.first.c_str(),url.c_str(),0)){
            return i.second;
        }
    }
    return m_default;
}

} // namespace http
} // namespace fox
