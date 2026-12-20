#include "atcore/AtCommandCatalog.hpp"

namespace atcore {

const std::vector<AtCommandEntry>& builtin_at_commands() {
    static const std::vector<AtCommandEntry> kCommands = {
        {"AT", "AT Command", "Check OK After receive"},
        {"ATI", "Display product identification information", ""},
        {"AT+CIMI", "Request international mobile subscriber identity", ""},
        {"AT+CGSN", "Request product serial number identification", ""},
        {"AT+CGMI", "Request manufacturer identification", "Request manufacturer identification"},
        {"AT+CGMM", "Request model identification",
         "This command is used to requests model identification text, which is intended to permit the user of the Module to identify the specific model."},
        {"AT+CRESET", "Reset the module", "This command is used to reset the module"},
        {"ATE0", "Disable command echo", ""},
        {"ATE1", "Enable command echo", ""},
        {"AT+CPIN?", "Check SIM Pin", ""},
        {"AT+CREG?", "Network registration", "Read Status"},
        {"AT+CPSI?", "Inquiring UE system information", "This command is used to return the UE system information"},
        {"AT+CNSMOD?", "Show network system mode", "This command is used to return the current network system mode"},
        {"AT+CSQ", "Query signal quality",
         "This command is used to return received signal strength indication <rssi> and channel bit error rate <ber> from the ME."},
        {"AT+CFUN?", "Set phone functionality", "Read functionality"},
        {"AT+CGACT?", "PDP context activate or deactivate",
         "The write command is used to activate or deactivate the specified PDP context"},
        {"AT+COPS?", "Operator selection", "Read Operator"},
        {"ATD0988888888;", "Mobile originated call to dial a number",
         "This command is used to dial a number for making a call."},
        {"AT+CHUP", "Disconnect existing call", "This command is used to disconnect existing call"},
        {"ATA", "Call answer",
         "This command is used to make remote station to go off-hook, e.g. answer an incoming call."},
        {"AT+CBC", "Read the voltage value of the power supply",
         "This command is used to read the voltage value of the power supply"},
        {"AT+CGPS=1", "Turn on GPS", ""},
        {"AT+CGPSINFO", "Read GPS", ""},
        {"AT+CMEE=2", "Enable verbose error reporting", "Reports human-readable +CME ERROR / +CMS ERROR text"},
        {"AT+CGMR", "Request firmware revision identification", "Reads module firmware version string"},
        {"AT+CESQ", "Extended signal quality", "Reports RXLEV, BER, RSCP, ECNO, RSRQ, and RSRP (recommended for 4G LTE)"},
        {"AT+CEREG?", "EPS (4G LTE) network registration", "Check LTE registration status (1=home, 5=roaming)"},
        {"AT+CGATT?", "Packet service attach status", "Check PS attach state (1=attached, 0=detached)"},
        {"AT+CGPADDR", "Show PDP IP address", "Displays IP address assigned to active PDP context"},
        {"AT+CICCID", "Read SIM ICCID (SIMCOM)", "Reads integrated circuit card ID from SIM"},
        {"AT+QCCID", "Read SIM ICCID (Quectel)", "Reads integrated circuit card ID from SIM"},
        {"AT+ICCID", "Read SIM ICCID (LYNQ)", "Reads integrated circuit card ID from SIM"},
        {"AT+QCSQ", "Extended LTE signal (Quectel)", "Reports RAT, RSSI, RSRP, SINR, and RSRQ"},
        {"AT+QNWINFO", "Network & band info (Quectel)", "Reports active access technology, operator, and LTE band"},
        {"AT+CNMP?", "Preferred network mode", "Reads preferred RAT selection (Auto / LTE / GSM)"},
        {"AT+CGNSSPWR=1", "Power on GNSS (SIMCOM A76XX)", "Enables GNSS subsystem on A76XX modules"},
        {"AT+CGNSSINFO", "Read GNSS fix info (SIMCOM A76XX)", "Returns fix mode, satellites, coordinates, altitude, and DOP"},
        {"AT+CELLINFO", "Nearby cell info (LYNQ)", "Queries serving and neighboring cell tower info"},
    };
    return kCommands;
}

const std::vector<QuickCommandButton>& common_quick_commands() {
    static const std::vector<QuickCommandButton> kButtons = {
        {"AT (Ping)", "AT\r\n"},
        {"Product Info (ATI)", "ATI\r\n"},
        {"Firmware (AT+CGMR)", "AT+CGMR\r\n"},
        {"Check SIM (AT+CPIN?)", "AT+CPIN?\r\n"},
        {"Signal (AT+CSQ)", "AT+CSQ\r\n"},
        {"Ext Signal (AT+CESQ)", "AT+CESQ\r\n"},
        {"LTE Reg (AT+CEREG?)", "AT+CEREG?\r\n"},
        {"GSM Reg (AT+CREG?)", "AT+CREG?\r\n"},
        {"Operator (AT+COPS?)", "AT+COPS?\r\n"},
        {"PDP IP (AT+CGPADDR)", "AT+CGPADDR\r\n"},
        {"IMEI (AT+CGSN)", "AT+CGSN\r\n"},
        {"IMSI (AT+CIMI)", "AT+CIMI\r\n"},
        {"Battery (AT+CBC)", "AT+CBC\r\n"},
        {"Verbose Err (CMEE=2)", "AT+CMEE=2\r\n"},
        {"Enable Echo (ATE1)", "ATE1\r\n"},
        {"Disable Echo (ATE0)", "ATE0\r\n"},
        {"Check Func (CFUN?)", "AT+CFUN?\r\n"},
        {"Func On (CFUN=1)", "AT+CFUN=1\r\n"},
        {"Func Off (CFUN=0)", "AT+CFUN=0\r\n"},
        {"Call Answer (ATA)", "ATA\r\n"},
        {"Hang Up (AT+CHUP)", "AT+CHUP\r\n"},
    };
    return kButtons;
}

const std::vector<QuickCommandButton>& simcom_quick_commands() {
    static const std::vector<QuickCommandButton> kButtons = {
        {"ICCID (AT+CICCID)", "AT+CICCID\r\n"},
        {"UE Info (AT+CPSI?)", "AT+CPSI?\r\n"},
        {"Read Band (AT+CNBP?)", "AT+CNBP?\r\n"},
        {"Net Mode (AT+CNMP?)", "AT+CNMP?\r\n"},
        {"A76XX GNSS On", "AT+CGNSSPWR=1\r\n"},
        {"A76XX GNSS Info", "AT+CGNSSINFO\r\n"},
        {"SIM7600 GPS On", "AT+CGPS=1\r\n"},
        {"SIM7600 GPS Info", "AT+CGPSINFO\r\n"},
        {"GPS 10s", "AT+CGPSINFO=10\r\n"},
        {"Stop GPS", "AT+CGPSINFO=0\r\n"},
        {"Read LBS", "AT+CLBS=4\r\n"},
        {"Reset (AT+CRESET)", "AT+CRESET\r\n"},
    };
    return kButtons;
}

const std::vector<QuickCommandButton>& quectel_quick_commands() {
    static const std::vector<QuickCommandButton> kButtons = {
        {"ICCID (AT+QCCID)", "AT+QCCID\r\n"},
        {"LTE Signal (AT+QCSQ)", "AT+QCSQ\r\n"},
        {"Net Info (QNWINFO)", "AT+QNWINFO\r\n"},
        {"Firmware (AT+QGMR)", "AT+QGMR\r\n"},
        {"Turn On GPS", "AT+QGPS=1\r\n"},
        {"Enable AGPS", "AT+QAGPS=1\r\n"},
        {"GPS Location", "AT+QGPSLOC=0\r\n"},
        {"GPS NMEA RMC", "AT+QGPSGNMEA=\"RMC\"\r\n"},
        {"Reset (CFUN=1,1)", "AT+CFUN=1,1\r\n"},
    };
    return kButtons;
}

const std::vector<QuickCommandButton>& lynq_quick_commands() {
    static const std::vector<QuickCommandButton> kButtons = {
        {"ICCID (AT+ICCID)", "AT+ICCID\r\n"},
        {"Cell Info", "AT+CELLINFO\r\n"},
        {"Enable LBS", "AT+GTPOS=1\r\n"},
        {"Read LBS", "AT+GTPOS=2\r\n"},
        {"Turn On GPS", "AT+MGPSC=1\r\n"},
        {"Start GPS", "AT+GPSINIT=1\r\n"},
        {"Turn Off GPS", "AT+MGPSC=0\r\n"},
        {"Reset (AT+RESET)", "AT+RESET\r\n"},
    };
    return kButtons;
}

const std::vector<QuickCommandButton>& gnss_http_fs_quick_commands() {
    static const std::vector<QuickCommandButton> kButtons = {
        {"GNSS On (A76XX)", "AT+CGNSSPWR=1\r\n"},
        {"GNSS Info (A76XX)", "AT+CGNSSINFO\r\n"},
        {"GNSS Off (A76XX)", "AT+CGNSSPWR=0\r\n"},
        {"GNSS On (Quectel)", "AT+QGPS=1\r\n"},
        {"GNSS Loc (Quectel)", "AT+QGPSLOC=2\r\n"},
        {"GNSS Off (Quectel)", "AT+QGPSEND\r\n"},
        {"PDP Contexts", "AT+CGDCONT?\r\n"},
        {"PDP IP (CGPADDR)", "AT+CGPADDR\r\n"},
        {"Ping 8.8.8.8 (SIM)", "AT+CPING=\"8.8.8.8\",1,4,64,1000,10000,255\r\n"},
        {"Ping 8.8.8.8 (QCT)", "AT+QPING=1,\"8.8.8.8\",4,4\r\n"},
        {"HTTP Init (SIM)", "AT+HTTPINIT\r\n"},
        {"HTTP Term (SIM)", "AT+HTTPTERM\r\n"},
        {"FS List (SIM)", "AT+FSLS\r\n"},
        {"FS Mem (SIM)", "AT+FSMEM\r\n"},
        {"FS List (Quectel)", "AT+QFLST=\"*\"\r\n"},
        {"FS Space (Quectel)", "AT+QFLDS=\"UFS\"\r\n"},
    };
    return kButtons;
}

}  // namespace atcore
