#include "config.h"
#include "log.h"

ConfigVar<int>::ptr g_int_value_config=Config::Lookup<int>("system.port",2778,"system port");

int main(int argc,char* argv[]){
    LOG_FMT_INFO(LOG_ROOT,"%d",g_int_value_config->getValue());
    LOG_FMT_INFO(LOG_ROOT,"%s",g_int_value_config->tostring().c_str());

    LOG_INFO(LOG_ROOT)<<g_int_value_config->getValue();
    LOG_INFO(LOG_ROOT)<<g_int_value_config->tostring().c_str();

    LOG_INFO(LOG_ROOT)<<g_int_value_config->getValue()<<g_int_value_config->tostring().c_str();

    return 0;
}