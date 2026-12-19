/*
 * OTAHandler.cpp
 *
 *  Created on: Sep. 10, 2019
 *      Author: Danny
 */

#include <Arduino.h>
#include <ArduinoOTA.h>
#include "OTAHandler.h"

#include "MsgLogHandler.h"


OTAHandler::OTAHandler() {
}

void OTAHandler::setup(const char *publicname, const char *otapasswd) {
	  ArduinoOTA.setHostname(publicname);
	  ArduinoOTA.setPassword(otapasswd);
	  ArduinoOTA.onStart([]() {
		MSGV("Start OTA");
	  });
	  ArduinoOTA.onEnd([]() {
		MSGV("End OTA");
	  });
	  ArduinoOTA.onProgress([](unsigned int progress, unsigned int total) {
		MSGV("Progress: %u%%\r", (progress / (total / 100)));
	  });
	  ArduinoOTA.onError([](ota_error_t error) {
		MSGV("Error[%u]: ", error);
		if (error == OTA_AUTH_ERROR) { MSGV("Auth Failed"); }
		else if (error == OTA_BEGIN_ERROR) { MSGV("Begin Failed"); }
		else if (error == OTA_CONNECT_ERROR) { MSGV("Connect Failed"); }
		else if (error == OTA_RECEIVE_ERROR) { MSGV("Receive Failed"); }
		else if (error == OTA_END_ERROR) { MSGV("End Failed"); }
	  });
	  ArduinoOTA.begin();
	  MSGV("OTA ready");
}

void OTAHandler::loop() {
	ArduinoOTA.handle();
}



