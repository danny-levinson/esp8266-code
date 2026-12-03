/*
 * switch_controller.h
 *
 *  Created on: Nov. 3, 2026
 *      Author: Danny
 */

#ifndef SRC_SWITCH_CONTROLLER_H_
#define SRC_SWITCH_CONTROLLER_H_

#define MAXSWITCHNAMELEN 40

class SwitchController
{
public:
	SwitchController(class WebHandlerBase *wbh);
	void setupSwitch();
	void loopSwitch();

	void registerSwitchRoutes(ESP8266WebServer &httpServer);
	bool restoreSwitchData();
	bool saveSwitchData();

	void configSendSwitchSection(WiFiClient &client, const char *toast);
	void configSendSwitchConfigSection(WiFiClient &client);
	void configSendSwitchActionSection(WiFiClient &client, const char *toast);

	void setSwitchParameters();
	void resetSwitchParameters();
	bool setSwitchParametersFromServer();
	void toggleSwitchEnable();
	void toggleSwitchAutomatic();
	void switchTheSwitch();
	void pollSwitchState();

private:
	DataSaver *switchConfigDataSaver;
	struct {
		int switchenabled, switchauto, switchon, switchoff;
		char switchname[MAXSWITCHNAMELEN];
	} switchConfigData;

	int msgcountin, msgcountout;			// reporting variables
	String switchIPAddress;   				// the switch ip address once we've found it, otherwise ""
	class WebHandlerBase *webhandler;		// just to ask if we are connected

	void setupMulticastUDP();				// called from setup
	void checkForMultiscanUdpMessages();	// called from loop
	bool checkForMultiscanUdpMessage();
	void processIncomingPacket(String &incomingPacket, String &loc);
	String getDeviceFriendlyName(String &loc);

	void perhapsAskForSwitchAddress(bool force);

	String switchAddress();
	int getSwitchState();
	bool setSwitchState(bool onOrOff);
	int checkSwitchState();
	void unsetSwitchState();
	int getCurrentSwitchState();
	bool isSwitchOn();

	void maybeActuateSwitch();				// called in loop to handle automatic action
};

extern class SwitchController *the_switch_controller;	// defined in temp_logger_main.cpp

#endif /* SRC_SWITCH_CONTROLLER_H_ */
