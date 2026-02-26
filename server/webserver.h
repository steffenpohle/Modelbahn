
#ifndef _WEBSERVER_H_
#define _WEBSERVER_H_

#include <UDPTCPNetwork.h>

class SimpleWebServer : public WebServer {
    private:
    protected:
    public:
        int HandleRequest (WebRequestBuffer *requestbuffer, WebServerClient *webclient);
};

#endif
