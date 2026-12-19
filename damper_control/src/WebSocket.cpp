/*
 * WebSocket.cpp
 *
 *  Created on: Aug. 20, 2026
 *      Author: Danny
 */


#include "WebSocket.h"

#include "ArduinoJson.h"

#include "FileSys.h"
#include "CommonGlobals.h"

#include "damper.h"
#include "MsgLogHandler.h"


// definitions of global constants declared in CommonGlobals & set by ui; initialized from file system file

int g_manual, g_damperopen;

g_data_struct g_data_with_names[] = {
	&cg_offset,       "offset",
	&cg_tzone,        "tzone",
	&cg_dst,          "dst",
	&g_manual,		 "manual",
	&g_damperopen,	 "damperopen",
	NULL, NULL
};

void WebSocketApp::do_activatemanual(uint8_t clientnum) { // @suppress("Member declaration not found")
	respondToButton(clientnum, "activatemanual", "1", g_manual, true);
}

void WebSocketApp::do_activateauto(uint8_t clientnum) {
	respondToButton(clientnum, "activateauto", "1", g_manual, false);
}

void WebSocketApp::do_opendamper(uint8_t clientnum) {
	respondToButton(clientnum, "opendamper", "1", g_damperopen, true);
	the_damper.open_damper();		// in damper.cpp
}

void WebSocketApp::do_closedamper(uint8_t clientnum) {
	the_damper.close_damper();		// in damper.cpp
	respondToButton(clientnum, "closedamper", "1", g_damperopen, false);
}


WebSocketApp::WebSocketApp(uint16_t port) : WebSocketBase(port) {
}

void WebSocketApp::handleAppWebSocketMessage(uint8_t num,
                                             WStype_t type,
											 const uint8_t *payload,
											 size_t len)
{
	//String pfx = "["+String(num)+"] ";		// num is the websocket connection id if needed for feedback
    if (type != WStype_TEXT) {
    	MSGV("message of unknown type '%d' ignored\n", type);
    	return;
	} else  if (strstr((char*)payload, "/activatemanual") != NULL) {
		MSGV( "manualactive was clicked");
		do_activatemanual(num);
	} else  if (strstr((char*)payload, "/activateauto") != NULL) {
		MSGV( "autoactive was clicked");
		do_activateauto(num);
	} else  if (strstr((char*)payload, "/opendamper") != NULL) {
		MSGV( "opendamper was clicked");
		do_opendamper(num);
	} else  if (strstr((char*)payload, "/closedamper") != NULL) {
		MSGV("closedamper was clicked");
		do_closedamper(num);
	} else {
		MSGV("bad socket request: %s", payload);
	}

/*	Examples of other messages we might want to handle:

    if (msg == "get_params") {
        wsSend(num, "params:mode=" + String(appMode) +
                     ",threshold=" + String(threshold));
    }

    if (msg.startsWith("set_mode=")) {
        appMode = msg.substring(9).toInt();
        wsSend(num, "mode updated");
    }

    if (msg.startsWith("set_threshold=")) {
        threshold = msg.substring(14).toInt();
        wsSend(num, "threshold updated");
    }
*/
}
