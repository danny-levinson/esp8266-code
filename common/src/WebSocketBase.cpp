/*
 * WebSocketBase.cpp
 *
 *  Created on: Aug. 20, 2026
 *      Author: Danny
 */

#include <ArduinoJson.h>
#include <WebSocketsServer.h>

#include "NTPtime.h"
#include "WebSocketBase.h"
#include "CommonGlobals.h"

#include "SerialDebugHelper.h"
#include "MsgLogHandler.h"


#define MSG(x) SPRTLN(1, x)


WebSocketBase::WebSocketBase(uint16_t port)
    : webSocket(port) // @suppress("Symbol is not resolved")
{
}

void WebSocketBase::setupWebsocket()
{
	common_globals.restoreDataFromFile();					// state data
    webSocket.begin();
    webSocket.onEvent([this](uint8_t num, WStype_t type, const uint8_t *cpayload, size_t clen) {

    	uint8_t payload[128+1];			// guarantee payload is null terminated
    	size_t len = 128;
    	if (clen >= len) {
    		MSGE("payload in websocket call is too long (%d)", clen);
    	}
    	else len = clen;
    	strncpy((char*)payload, (const char*)cpayload, len);
    	if (payload[len] != 0) payload[len] = '\0';

    	// Common handling first
        if (! this->handleCommonWebSocketMessage(num, type, payload, len)) {

        	// App-specific handling if not handled by common
        	this->handleAppWebSocketMessage(num, type, payload, len);
        }
    });
}

/*
 * Handles an assortment of common commands for setting/retrieving
 * javascript variable data
 */
bool WebSocketBase::handleCommonWebSocketMessage(uint8_t num,
                                                 WStype_t type,
                                                 const uint8_t *payload,
												 size_t len)
{
	switch (type) {
	default:
		MSGV("[%d] type: %d (pong is %d)", num, type, WStype_PONG);
		return false;

	case WStype_CONNECTED: {               // if a new websocket connection is established
        IPAddress ip = webSocket.remoteIP(num);
        MSGV("[%d] Connected from %d.%d.%d.%d url: %s", num, ip[0], ip[1], ip[2], ip[3], (const char*)payload);
    	}
		//wsSend(num, "hello from base");
    	return len == 0 ? true : false;

    // note: we are the server so we should be sending pings (at a lower level), not receiving them
	case WStype_PING:
		MSGV("[%d] ping", num);
		return true;
	case WStype_PONG:	// ignore, as this should already have been handled at a lower level
		MSGV("[%d] pong", num);
		return true;

	case WStype_TEXT:
        if (strcmp((const char*)payload, "ping") == 0) {			// drop this?
        	wsSend(num, "pong", 4);
        	return true;
        }
        if (strstr((const char*)payload, "/updatetime") != NULL) {
        	sendTimeData(num);
        	return true;
        }
        if (strstr((const char*)payload, "/initialise") != NULL) {
    		//MSGV("[%d] initialising: %s", num, (const char*)payload);
    		sendInitData(num);
    		return true;
    	}
        if (strstr((const char*)payload, "/change?") != NULL) {				// handle changes to global (gdata) variables
    		MSGV("[%d] change: %s", num, (const char*)payload);
    		char *varname; int varval, radio;
    		parseSocketChangePayload((const char*)payload, &varname, varval, radio);
    		if (varname == NULL) { MSGE("message not found in handleCommonWebSocketMessage()"); }
    		else common_globals.setVarByName(varname, varval, radio);
    		return true;
        }
        if (strstr((const char*)payload, "/demo") != NULL) {
        	common_globals.showGVars();
        	//do_demo();
        	return true;
        }
        return false;

    case WStype_DISCONNECTED:             // if the websocket is disconnected
    	MSGV("[%d] Disconnected!\n", num);
    	return true;
    }
	return false;
}

/*
 * Expects particular handling by the html & javascript code
 */
void WebSocketBase::sendInitData(uint8_t clientnum) {
	StaticJsonDocument<1500> jsonBuffer;     // .add fails silently if space is insufficient
	JsonObject root = jsonBuffer.createNestedObject();
	JsonObject data = jsonBuffer.createNestedObject();
	int i;
	if (common_globals.dataWasInitialised()) {
		for (i=0; g_data_with_names[i].gvar != NULL; i++) {
			data[g_data_with_names[i].uiname] = *g_data_with_names[i].gvar;
		}
	}
	root["initData"] = data;
	//SPRNTF(1, "jsonBuffer usage: %d for %d items\r\n", jsonBuffer.memoryUsage(), i); // last measured at 1034
	String jsonout;
	serializeJson(root, jsonout);
	//SPRTLN(1, "json string: "+jsonout);
	SPRTLN(1, "sent bytes: "+String(jsonout.length())); // last measured at 261
	wsSend(clientnum, jsonout.c_str(), jsonout.length());
}

void WebSocketBase::respondToButton(uint8_t clientnum, char *b_name, char *b_val, int &g_vbl, int g_val) {
	StaticJsonDocument<100> jsonBuffer;     // .add fails silently if space is insufficient
	JsonObject root = jsonBuffer.createNestedObject();
	//root["seqNum"] = seqnum;
	root[b_name] = b_val;
	//SPRNTF(1, "jsonBuffer usage: %d\r\n", jsonBuffer.memoryUsage()); // last measured at 50
	String jsonout;
	serializeJson(root, jsonout);
	//SPRTLN(1, "sent bytes: "+String(jsonout.length())); // last measured at 31
	wsSend(clientnum, jsonout.c_str(), jsonout.length());
	g_vbl = g_val;
	common_globals.saveDataToFile();
}


void WebSocketBase::loopWebsocket()
{
	webSocket.loop();
}

// special "times":
//	999 - initial value in web page
//  888 - websocket is open, interval timer is set up
//  777 - ntp server has not yet responded

void WebSocketBase::sendTimeData(uint8_t clientnum) {
	int tzone, dst, offset;
	SPRNTF(1, "Sending time data (sckt): %d, %d, %d\n", cg_tzone, cg_dst, cg_offset);
	StaticJsonDocument<100> jsonBuffer;     // .add fails silently if space is insufficient
	JsonObject root = jsonBuffer.createNestedObject();
	//root["seqNum"] = seqnum;
	root["curTime"] = "777";
	if (NTPtimeManager.isReady()) {
		static char tmbuff[20];
		root["curTime"] = NTPtimeManager.getTimeString(20, tmbuff, NTPtimeManager.getAdjustedTime(tzone, dst, offset));
		SPRNTF(1, "curTime = %s (from %s)\n", root["curTime"], tmbuff);
	}
	//SPRNTF(1, "jsonBuffer usage: %d\r\n", jsonBuffer.memoryUsage()); // last measured at 50
	String jsonout;
	serializeJson(root, jsonout);
	//MSG("sent bytes: "+String(jsonout.length())); // last measured at 31
	wsSend(clientnum, jsonout.c_str(), jsonout.length());
}


void WebSocketBase::wsSend(uint8_t num, const char *msg, size_t len)
{
	webSocket.sendTXT(num, msg, len);
}


char *WebSocketBase::getStrSocketPayloadParam(const char *payload, char *param, char *outstr, int outlen) {
  char pstr[40];
  sprintf(pstr, "?%s=", param);
  char *p = strstr((char*)payload, pstr);
  if (p == NULL) {
    sprintf(pstr, "&%s=", param);
    p = strstr(payload, pstr);
  }
  if (p == NULL) return 0;
  p += strlen(param) + 2;
  char *q = strchr(p, '&');
  if (q != NULL) {
	  int l = min(outlen, q-p);
	  strncpy(outstr, p, q-p);
	  outstr[q-p] = '\0';
  } else {
	  strncpy(outstr, p, outlen);
	  outstr[outlen] = '\0';
  }
  return outstr;
}

void WebSocketBase::parseSocketChangePayload(const char *payload, char **varname, int &varval, int &radio) {
  const int outlen = 40;
  static char outstr[outlen+1];
  char *tstr = getStrSocketPayloadParam(payload, "t", outstr, outlen);
  radio = tstr != NULL && strcmp(tstr, "radio") == 0;
  char *vstr = getStrSocketPayloadParam(payload, "v", outstr, outlen);
  varval = (strcmp(vstr, "true") == 0) ? 1 : (strcmp(vstr, "false") == 0) ? 0 : atoi(vstr);
  (*varname) = getStrSocketPayloadParam(payload, "n", outstr, outlen);
}
