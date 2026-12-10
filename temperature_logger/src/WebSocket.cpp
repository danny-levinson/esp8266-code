/*
 * WebSocket.cpp
 *
 *  Created on: Sep. 29, 2026
 *      Author: Danny
 */


#include "WebSocket.h"

#include "SerialDebugHelper.h"
#include "ArduinoJson.h"

#include "FileSys.h"
#include "CommonGlobals.h"
#include "MsgLogHandler.h"

#include "store_temps.h"
#include "temperature_filing.h"
#include "temperature_logger.h"
#include "WebHandler.h"

// definitions of global constants declared in CommonGlobals & set by ui; initialized from file system file

int g_manual;

g_data_struct g_data_with_names[] = {
	&cg_offset,       "offset",
	&cg_tzone,        "tzone",
	&cg_dst,          "dst",
	&g_manual,		  "manual",		// for illustration
	//&g_calib,		  "temperature offset",
	NULL, NULL
};


WebSocketApp::WebSocketApp(uint16_t port) : WebSocketBase(port) {
}

void WebSocketApp::handleAppWebSocketMessage(uint8_t num,	// num is the websocket connection id if needed for feedback
                                             WStype_t type,
                                             const uint8_t *payload,
											 size_t len)
{
	//MSGV("[%d] (%d) handleAppWebSocketMessage payload: '%s'", num, len, (const char*)payload);
	if (type != WStype_TEXT && type != WStype_CONNECTED) {
    	SPRNTF(1, "message of unknown type '%d' ignored\n", type);
    	return;
    } else  if (strstr((const char*)payload, "/getData?") != NULL) {
		int dstart = 0, ndata = 0, nskip = 1, sqnum = 0;
		parseSocketGetdataPayload((char*)payload, dstart, ndata, nskip, sqnum);         // pass by reference
		MSGV("[%d] send+ = %d, from = %d, skip=%d, sqn=%d", num, ndata, dstart, nskip, sqnum);
		if (ndata > 0) {
			sendData(num, sqnum, dstart, ndata, nskip);
		}
	} else if (strstr((char*)payload, "/update?") != NULL) {
		int lasttime = 0, nskip = 1, sqnum = 0;
		parseSocketUpdatePayload((char*)payload, lasttime, nskip, sqnum);
		MSGV("[%d] update from %d", num, lasttime);
		sendUpdate(lasttime, nskip, sqnum);
		// end graph handling
	} else {
		SPRNTF(1, "bad socket request: %s\n", payload);
	}
}

// ------------------------------------ begin graph handling --------------------------------------

void WebSocketApp::parseSocketGetdataPayload(char *payload, int &dstart, int &ndata, int &nskip, int &sqnum) {
	dstart = getIntSocketPayloadParam(payload, "s");
	ndata =  getIntSocketPayloadParam(payload, "n");
	nskip =  getIntSocketPayloadParam(payload, "k");
	sqnum =  getIntSocketPayloadParam(payload, "q");
	MSGV("parseSocketGetdataPayload: %d, %d, %d, %d", dstart, ndata, nskip, sqnum);
}

void WebSocketApp::parseSocketUpdatePayload(char *payload, int &lasttime, int &nskip, int &sqnum) {
	lasttime = getIntSocketPayloadParam(payload, "l");
	nskip    =  getIntSocketPayloadParam(payload, "k");
	sqnum    =  getIntSocketPayloadParam(payload, "q");
}

int WebSocketApp::getIntSocketPayloadParam(char *payload, char *param) {
	char pstr[40];
	sprintf(pstr, "?%s=", param);
	char *p = strstr((char*)payload, pstr);
	if (p == NULL) {
		sprintf(pstr, "&%s=", param);
		p = strstr(payload, pstr);
	}
	if (p == NULL) {
		MSGE("param %s not found in payload", param);
		return 0;
	}
	return atoi(p+3);
}


// reused in various places
static StaticJsonDocument<5000> jsonBuffer;     // .add fails silently if space is insufficient
static String jsonout;

// send data via websocket

void WebSocketApp::sendData(int clientnum, int seqnum, int dstart, int ndata, int nskip) {
	//MSGV("sending data");
	// 796 bytes in the JsonDocument is sufficient for just 20 sets of data
	jsonBuffer.clear();
	JsonObject root = jsonBuffer.createNestedObject();
	JsonArray data = root.createNestedArray("timetempflagdata");
	root["entries_represented"] = 0;
	root["seqNum"] = seqnum;
	root["curTemp"] = the_temperature_logger.getLastTemperatureAsString(g_calib/10.0);
	root["timetempflagdata"] = data;

	const int MAXRETURNS = 120;
	static qentry qearr[MAXRETURNS];
	int nmax = ndata < MAXRETURNS ? ndata : MAXRETURNS;
	MSGV("gathering data, max returns: %d", nmax);
	unsigned long gtime = millis();
	std::tuple<int, int, int> rdata = gatherData(qearr, dstart, nmax, nskip);
	nmax = std::get<0>(rdata);
	MSGV("gathered data: %d after %d msecs", nmax, millis() - gtime);
	root["entrRep"] = std::get<1>(rdata);
	root["atEnd"] =  std::get<2>(rdata);
	//MSGV("adding data: %d", nmax);
	for (int i=0; i < nmax; i++) {
		qentry qe = qearr[i];
		data.add(qe.flags);
		data.add<unsigned long>(qe.ptime);                        // either actual time or millis since start
		data.add(qe.temp);
	}
	MSGV("jsonBuffer usage: %d", jsonBuffer.size());
	jsonout = "";
	serializeJson(root, jsonout);
	//MSGV("sending bytes: %d", jsonout.length());
	webSocket.sendTXT(clientnum, jsonout.c_str(), jsonout.length());
	MSGV("sent bytes: %d", jsonout.length());
}


// !!!
// 1. need to make lasttime, time in qentry & all params exchanged via websockets uint32_t
// 2. need to factor sendUpdate & sendData together

void WebSocketApp::sendUpdate(int lasttime, int nskip, int sqnum) {
	// TODO
}
