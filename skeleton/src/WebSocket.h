/*
 * WebSocket.h
 *
 *  Created on: Sep. 29, 2026
 *      Author: Danny
 */

#ifndef WEBSOCKET_H_
#define WEBSOCKET_H_


#include "WebSocketBase.h"


class WebSocketApp : public WebSocketBase
{
public:
    WebSocketApp(uint16_t port = 81);

protected:
    void handleAppWebSocketMessage(uint8_t num,
                                   WStype_t type,
                                   const uint8_t *payload,
								   size_t len) override;
};




#endif /* WEBSOCKET_H_ */
