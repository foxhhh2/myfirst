#pragma once

#include <string>
#include <memory>
#include <functional>
#include <unordered_map>
#include <vector>
#include <shared_mutex>
#include "server/http/http.h"
#include "server/http/http_session.h"

namespace fox{
namespace http{

class Servlet{
public:
    virtual ~Servlet()=default;
    Servlet(const std::string& name):m_name(name){}

    virtual int32_t handle(std::shared_ptr<HttpRequest> requst,
        std::shared_ptr<HttpResponse>& response,std::shared_ptr<HttpSession> session)=0;
    
    const std::string& gte_name()const{return m_name;}

protected:
    std::string m_name;
};

class NotFoundServlet:public Servlet{
public:
    NotFoundServlet():Servlet("NotFoundServlet"),m_rep(std::make_shared<HttpResponse>(0x11)){
        m_rep->set_header("Content-Type","text/html");
        m_rep->body(RSP_BODY);
        m_rep->status(HttpStatus::NOT_FOUND);
        m_rep->set_header("Server","fox/1.0.0");
    }

    int32_t handle(std::shared_ptr<HttpRequest> requst,
        std::shared_ptr<HttpResponse>& response,std::shared_ptr<HttpSession> session)override{
        response=m_rep;
        return 0;
    }

private:
    std::shared_ptr<HttpResponse> m_rep;
    const std::string RSP_BODY="<html><head><title>404 Not Found"
        "</title></head><body><h1>Not Found"
        "</h1><p>The requested URL /dasd was not found on this server."
        "</p></body></html>";
};

class FunctionServlet:public Servlet{
public:
    using callback=std::function<int32_t(std::shared_ptr<HttpRequest> requst,
        std::shared_ptr<HttpResponse> response,std::shared_ptr<HttpSession> session)>;
    
    FunctionServlet(callback cb);

    int32_t handle(std::shared_ptr<HttpRequest> requst,
        std::shared_ptr<HttpResponse>& response,std::shared_ptr<HttpSession> session)override;

private:
    callback m_cb;
};

class ServletDispatch:public Servlet{
public:
    ServletDispatch();

    int32_t handle(std::shared_ptr<HttpRequest> requst,
        std::shared_ptr<HttpResponse>& response,std::shared_ptr<HttpSession> session)override;

    std::shared_ptr<Servlet> get_default()const{return m_default;}
    void set_default(std::shared_ptr<Servlet> ds){m_default=ds;}

    void add_servlet(const std::string& url,std::shared_ptr<Servlet> slt);
    void add_servlet(const std::string& url,FunctionServlet::callback cb);
    void add_glob_servlet(const std::string& url,std::shared_ptr<Servlet> slt);
    void add_glob_servlet(const std::string& url,FunctionServlet::callback cb);

    void del_servlet(const std::string& url);
    void del_glob_servlet(const std::string& url);
    
    std::shared_ptr<Servlet> get_servlet(const std::string& url);
    std::shared_ptr<Servlet> get_glob_servlet(const std::string& url);

    std::shared_ptr<Servlet> get_matched_servlet(const std::string& url);

private:
    std::shared_mutex m_sh_mtx;
    //url(/fox/xxx)->servlet
    std::unordered_map<std::string,std::shared_ptr<Servlet>> m_datas;
    //url(/fox/*)->servlet
    std::vector<std::pair<std::string,std::shared_ptr<Servlet>>> m_globs;
    //默认servlet，所有路径都没有匹配到
    std::shared_ptr<Servlet> m_default;
};
    
} // namespace http
} // namespace fox
