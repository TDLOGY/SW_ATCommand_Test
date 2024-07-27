using COMPort;
using System;
using System.Collections.Generic;
using System.IO;
using System.Text;
using System.Windows.Forms;
using System.Xml.Linq;
using XML_Configuration;
using System.Drawing;
using System.Text.RegularExpressions;
using uPLibrary.Networking.M2Mqtt.Messages;

namespace SerialTest
{
    public partial class FormMain : Form
    {
        string fileConfig = "config.xml";
        XML_Config Configuration;

        enum Manufacturer
        {
            SIMCOM,
            Quectel,
            Lynq,
            NeoWay
        }

        Manufacturer simManufacture = Manufacturer.SIMCOM;

        public FormMain()
        {
            InitializeComponent();

            Load_Config();

            COMPort_Init();

            AT_Command_Init();
        }

        #region Config
        public void Load_Config()
        {
            var currentDirectory = Directory.GetCurrentDirectory();
            var configFilepath = Path.Combine(currentDirectory, fileConfig);

            Configuration = new XML_Config(configFilepath);
        }

        #endregion

        #region Console

        private void btnClrConsole_Click(object sender, EventArgs e)
        {
            ConsoleSetText("", Color.Blue);
        }

        private void ConsoleApend(string text, Color color)
        {
            if (console.InvokeRequired)
            {
                Action<string, Color> d = ConsoleApend;
                try
                {
                    this.Invoke(d, new object[] { text , color });
                }
                catch { }
            }
            else
            {
                console.SelectionColor = color;
                console.SelectionLength = text.Length; // now we prepare the new formatting
                console.SelectedText = text;           // this inserts the new text 
                console.ScrollToCaret();
            }
        }
        
        private void ConsoleSetText(string text, Color color)
        {
            if (console.InvokeRequired)
            {
                Action<string, Color> d = ConsoleSetText;
                this.Invoke(d, new object[] { text , color });
            }
            else
            {
                console.Text = text;
                console.SelectionColor = color;
                console.SelectionStart = console.Text.Length;
                console.ScrollToCaret();
            }
        }

        #endregion

        #region UART

        XElement serialConfig;
        XElement portConfig;
        XElement baudrateConfig;
        SerialCom serial;
        bool connected = false;

        System.Timers.Timer uartTimer;

        private Action stateMachine = null;
        private Action<byte[], int> RxMsgISR = null;

        private string[] _listBaudRate = new string[4] { "9600", "57600", "115200", "921600" };
        private List<COMPortInfo> _listCOMPort;
        private COMPortSetup ComPortSetup;

        public void COMPort_Init()
        {
            serialConfig = XML_Config.XML_ConfigGet(Configuration.config, "Serial", "");
            portConfig = XML_Config.XML_ConfigGet(serialConfig, "Port", "COM1");
            baudrateConfig = XML_Config.XML_ConfigGet(serialConfig, "Baudrate", "115200");

            serial = new SerialCom(SerialPortOnRx);

            uartTimer = new System.Timers.Timer();
            uartTimer.Interval = 100;
            uartTimer.Enabled = true;
            uartTimer.Elapsed += UartTimer_Elapsed;
            uartTimer.Start();

            // Init
            COM_Port_Refesh();

            ComPortSetup.Port = portConfig.Value;
            ComPortSetup.baudRate = int.Parse(baudrateConfig.Value);
        }

        private void UartTimer_Elapsed(object sender, System.Timers.ElapsedEventArgs e)
        {
            uartTimer.Stop();
            stateMachine?.Invoke();
            uartTimer.Start();
        }

        private void listCOM_SelectedIndexChanged(object sender, EventArgs e)
        {
            string[] temp = listCOM.Text.Split('-');
            if(temp.Length > 0)
            {
                portConfig.Value = temp[0];
            }
        }

        private void listBaud_SelectedIndexChanged(object sender, EventArgs e)
        {
            baudrateConfig.Value = listBaud.Text;
        }

        void COM_Port_Refesh()
        {

            _listCOMPort = COMPortInfo.GetCOMPortsInfo();
            ComPortSetup = new COMPortSetup();

            listCOM.Items.Clear();
            int SelectedIndex = -1; int cnt = 0;

            if(_listCOMPort.Count > 0)
            {
                SelectedIndex = 0;
            }
            foreach (COMPortInfo port in _listCOMPort)
            {
                listCOM.Items.Add(port.Name + " - " + port.Description);
                if(port.Description.Contains(" AT ") || port.Description.Contains(" at "))
                {
                    SelectedIndex = cnt;
                }
                cnt++;
            }

            if(SelectedIndex != -1)
            {
                listCOM.SelectedIndex = SelectedIndex;
            }

            listBaud.Items.Clear();

            foreach (string baud in _listBaudRate)
            {
                listBaud.Items.Add(baud);
            }

            listBaud.SelectedIndex = 2;
        }


        private void btn_Refresh_Click(object sender, EventArgs e)
        {
            COM_Port_Refesh();
        }

        private void Com_Connect()
        {
            string selectedCOM = ComPortSetup.Port;
            int selectedBaud = ComPortSetup.baudRate;

            if (listBaud.Items.Count > 0)
            {
                int selectedIdx = listBaud.SelectedIndex;
                selectedBaud = int.Parse(_listBaudRate[selectedIdx]);
            }
            if (listCOM.Items.Count > 0)
            {
                int selectedIdx = listCOM.SelectedIndex;
                selectedCOM = _listCOMPort[selectedIdx].Name;
            }
            ComPortSetup.baudRate = selectedBaud;
            ComPortSetup.Port = selectedCOM;

            if (serial.OpenCOM(ComPortSetup))
            {
                ConsoleApend("COM Port connect successfull!\n", Color.Green);
                st_connection.Text = "Status: Connected";
                connect.Text = "Disconnect";
                connected = true;
            }
            else
            {
                ConsoleApend("Connect Failed, please check COM port!\n", Color.Red);
            }
        }

        private void Com_Disconnect()
        {
            serial.CloseCOM();
            connected = false;

            connect.Text = "Connect";
            st_connection.Text = "Status: Disconnected";
           
        }

        private void Connect_Click(object sender, EventArgs e)
        {
            if(connected == false)
            {
                Com_Connect();
            }
            else
            {
                Com_Disconnect();
            }
        }

        private void ATCommand_Send(string cmd)
        {
            if(connected)
            {
                try
                {
                    ConsoleApend("\n" + cmd, Color.Blue);
                    byte[] bytes = Encoding.UTF8.GetBytes(cmd);
                    serial.Write(bytes, 0, bytes.Length);
                }
                catch {
                    ConsoleApend("COM Write Error!\n", Color.Red);
                }
            }
            else
            {
                ConsoleApend("\n" + cmd + "\n", Color.Red);
                ConsoleApend("COM Port are not connected! \n", Color.Red);
            }
        }

        private void ATCommand_Send(byte[] data, int len)
        {
            string cmd = Encoding.UTF8.GetString(data).Replace("\r", "").TrimEnd('\0');
            if (connected)
            {
                serial.Write(data, 0, len);
                ConsoleApend("\n" + cmd + "\n", Color.Blue);
            }
            else
            {
                ConsoleApend("\n" + cmd + "\n", Color.Red);
            }
        }

        private void SerialPortOnRx(byte[] data, int len)
        {
            string result = Encoding.UTF8.GetString(data).Replace("\r", "").TrimEnd('\0');
            ConsoleApend(result, Color.Green);

            RxMsgISR?.Invoke(data, len);
        }

        #endregion

        #region Status Strip
        private void st_Device_Model_Set(string text)
        {
            if (console.InvokeRequired)
            {
                Action<string> d = st_Device_Model_Set;
                this.Invoke(d, new object[] { text});
            }
            else
            {
                st_DeviceModel.Text = text;
            }
        }

        private void st_Status_Set(string text)
        {
            if (console.InvokeRequired)
            {
                Action<string> d = st_Status_Set;
                this.Invoke(d, new object[] { text });
            }
            else
            {
                st_connection.Text = text;
            }
        }

        private void st_Manufacture_Set(string text)
        {
            if (console.InvokeRequired)
            {
                Action<string> d = st_Manufacture_Set;
                this.Invoke(d, new object[] { text });
            }
            else
            {
                st_Manufacture.Text = text;
            }
        }
        #endregion       

        #region AT Command
        const int RX_BUF_LEN = 512;
        int ATCommandState = 0;
        int ATCommandState_NextSucess = 0;
        int ATCommandState_NextFail = 0;
        int ATCommandTimeout = 0;
        int CSQ = 0;
        DateTime tickSend;


        void AT_Command_Send_Time(string msg, int waitState, int sucessState, int failState, int timeout)
        {
            ATCommand_Send(msg);
            tickSend = DateTime.Now;
            ATCommandState = waitState;
            ATCommandState_NextFail = failState;
            ATCommandState_NextSucess = sucessState;
            if (timeout < 100)
            {
                timeout = 100;
            }
            ATCommandTimeout = timeout;
        }

        void AT_Command_Send_Time(byte[] data, int len, int newState, int sucessState, int failState, int timeout)
        {
            ATCommand_Send(data, len);
            tickSend = DateTime.Now;
            ATCommandState = newState;
            ATCommandState_NextFail = failState;
            ATCommandState_NextSucess = sucessState;
            if (timeout < 100)
            {
                timeout = 100;
            }
            ATCommandTimeout = timeout;
        }

        void AT_Command_StateMachine()
        {
            switch (ATCommandState)
            {
                case 1:
                case 3:
                case 5:
                case 7:
                case 9:
                case 11:
                case 13:
                case 15:
                case 17:
                case 21:
                case 23:
                case 25:
                case 27:
                case 29:
                    if ((DateTime.Now - tickSend).TotalMilliseconds> ATCommandTimeout)
                    {
                        ATCommandState = ATCommandState_NextFail;
                    }
                    break;
                case 0:
                    AT_Command_Send_Time("AT\r\n", 1, 2, 0, 2000);
                    break;
                case 2:
                    AT_Command_Send_Time("ATE0\r\n", 1, 12, 0, 2000);
                    break;
                case 8:
                    AT_Command_Send_Time("AT+CGMI\r\n", 9, 10, 65535, 2000);
                    break;
                case 10:
                    AT_Command_Send_Time("AT+CGMM\r\n", 11, 12, 65535, 2000);
                    break;
                case 12:
                    AT_Command_Send_Time("AT+CGSN\r\n", 13, 14, 65535, 2000);
                    break;
                case 14:
                    AT_Command_Send_Time("ATI\r\n", 15, 22, 65535, 2000);
                    break;
                case 16:
                    AT_Command_Send_Time("AT+CNBP?\r\n", 17, 22, 65535, 2000);
                    break;
                case 22:
                    AT_Command_Send_Time("AT+CPIN?\r\n", 23, 24, 65535, 2000);
                    break;
                case 24:
                    AT_Command_Send_Time("AT+CIMI\r\n", 25, 26, 65535, 2000);
                    break;
                case 26:
                    if(simManufacture == Manufacturer.SIMCOM)
                    {
                        AT_Command_Send_Time("AT+CICCID\r\n", 27, 38, 65535, 2000);
                    }
                    else if (simManufacture == Manufacturer.Quectel)
                    {
                        AT_Command_Send_Time("AT+QCCID\r\n", 29, 38, 65535, 2000);
                    }
                    else if (simManufacture == Manufacturer.Lynq)
                    {
                        AT_Command_Send_Time("AT+ICCID\r\n", 29, 38, 65535, 2000);
                    }
                    else
                    {
                        AT_Command_Send_Time("AT+CICCID\r\n", 27, 38, 65535, 2000);
                    }
                    break;
                case 28:
                    break;
                case 38:
                    CSQ = 0;
                    AT_Command_Send_Time("AT+CSQ\r\n", 39, 42, 40, 2000);
                    break;
                case 40:
                    if ((DateTime.Now - tickSend).TotalMilliseconds > 2000)
                    {
                        ATCommandState = 38;
                    }
                    break;
                case 42:
                    AT_Command_Send_Time("AT+CPSI?\r\n", 43, 44, 44, 2000);
                    break;
                case 44:
                    ATCommandState = 99;
                    break;
                case 99:
                    break;
                default:
                    ATCommandState = 65535;
                    break;
            }
        }


        void write_file(string sim_imei)
        {
            string newFileName = "sim_imei.csv";

            if (!File.Exists(newFileName))
            {
                File.AppendAllText(newFileName, "Time, Module IMEI, SIM IMEI, SIM ICCID\n");
            }

            File.AppendAllText(newFileName, sim_imei);
        }

        string module_imei = "";
        string sim_imei = "";
        string sim_CICCID = "";
        void AT_Command_MsgRx(byte[] data, int len)
        {
            string result = Encoding.UTF8.GetString(data).Replace("\r", "").TrimEnd('\0');
            switch (ATCommandState)
            {
                case 1:
                    if (result.Contains("OK"))
                    {
                        ATCommandState = ATCommandState_NextSucess;
                    }
                    break;
                case 3:
                    if (result.Contains("OK"))
                    {
                        ATCommandState = ATCommandState_NextSucess;
                    }
                    break;

                case 9:
                    if (result.Contains("OK"))
                    {
                        ATCommandState = ATCommandState_NextSucess;
                    }

                    if (result.Contains("+CGMI"))
                    {
                        string temp1 = result.Substring(result.IndexOf("+CGMI") + 6);
                        temp1 = temp1.Replace("\r", "");
                        temp1 = temp1.Replace("\n", "");
                        temp1 = temp1.Replace("OK", "");
                        st_Manufacture_Set("Manufacture: " + temp1);
                    }

                    break;
                case 11:
                    if (result.Contains("OK"))
                    {
                        ATCommandState = ATCommandState_NextSucess;
                    }
                    
                    if (result.Contains("+CGMM"))
                    {
                        string temp1 = result.Substring(result.IndexOf("+CGMM") + 6);
                        temp1 = temp1.Replace("\r", "");
                        temp1 = temp1.Replace("\n", "");
                        temp1 = temp1.Replace("OK", "");
                        st_Device_Model_Set("Device Model: " + temp1);
                    }
                    break;

                case 13:
                    if (result.Contains("OK"))
                    {
                        ATCommandState = ATCommandState_NextSucess;
                    }
                    else if (result.Contains("ERROR"))
                    {
                        ATCommandState = ATCommandState_NextSucess;
                    }
                    break;
                case 15:
                    if (result.Contains("OK"))
                    {
                        ATCommandState = ATCommandState_NextSucess;
                    }

                    if (result.Contains("LYNQ"))
                    {
                        simManufacture = Manufacturer.Lynq;
                    }
                    if (result.Contains("Quectel"))
                    {
                        simManufacture = Manufacturer.Quectel;
                    }
                    if (result.Contains("Model"))
                    {
                        string temp1 = result.Substring(result.IndexOf("Model") + 6);
                        temp1 = temp1.Replace("\r", "");
                        temp1 = temp1.Replace("\n", "");
                        temp1 = temp1.Replace("OK", "");
                        st_Device_Model_Set("Device Model: " + temp1);
                    }

                    if (result.Contains("Manufacturer"))
                    {
                        string temp1 = result.Substring(result.IndexOf("Manufacturer") + 12);
                        temp1 = temp1.Replace("\r", "");
                        temp1 = temp1.Replace("\n", "");
                        temp1 = temp1.Replace("OK", "");
                        st_Manufacture_Set("Manufacturer: " + temp1);
                    }

                    if (result.Contains("IMEI"))
                    {
                        string temp1 = result.Replace("IMEI", "");
                        temp1 = temp1.Replace("\r", "");
                        temp1 = temp1.Replace("\n", "");
                        temp1 = temp1.Replace("OK", "");
                        temp1 = temp1.Replace(":", "");
                        temp1 = temp1.Replace(" ", "");
                        module_imei = temp1;
                    }
                
                    break;
                case 17:
                    if (result.Contains("OK"))
                    {
                        ATCommandState = ATCommandState_NextSucess;
                    }

                    if (result.Contains("+CNBP: "))
                    {
                        string temp1 = result.Substring(result.IndexOf("+CNBP: ") + 7);
                        string[] band = temp1.Split(',');
                        long band_hex = Convert.ToInt64(band[1].Replace("\n", ""), 16);

                        string band_support_fdd = "LTE-FDD: ";
                        string band_support_tdd = "LTE-TDD: ";
                        for (int i = 0; i < 32; i++)
                        {
                            if(((band_hex >> i) & 0x01) != 0x00)
                            {
                                band_support_fdd += "B" + (i + 1).ToString() + " ";
                            }
                        }

                        for (int i = 32; i < 41; i++)
                        {
                            if (((band_hex >> i) & 0x01) != 0x00)
                            {
                                band_support_tdd += "B" + (i + 1).ToString() + " ";
                            }
                        }
                        ConsoleApend(band_support_fdd + "\n", Color.Violet);
                        ConsoleApend(band_support_tdd + "\n", Color.Violet);
                    }   
                    break;
                case 23:
                    if (result.Contains("OK"))
                    {
                        ATCommandState = ATCommandState_NextSucess;
                    }
                    else if (result.Contains("ERROR"))
                    {
                        ATCommandState = ATCommandState_NextFail;
                    }
                    break;
                case 25:
                    if (result.Contains("OK"))
                    {
                        ATCommandState = ATCommandState_NextSucess;
                    }
                    {
                        string temp = "";
                        temp = result.Replace("OK", "");
                        temp = temp.Replace("\n", "");
                        temp = temp.Replace("\r", "");

                        if(temp.Length > 10)
                        {
                            sim_imei = temp;
                        }
                    }
                    break;
                case 27:
                    if (result.Contains("OK"))
                    {
                        ATCommandState = ATCommandState_NextSucess;
                    }
                    else if (result.Contains("ERROR"))
                    {
                        ATCommandState = ATCommandState_NextFail;
                    }
                    {
                        string temp1 = "";
                        temp1 = result.Replace("OK", "");
                        temp1 = temp1.Replace("+ICCID:", "");
                        temp1 = temp1.Replace(" ", "");
                        temp1 = temp1.Replace("\n", "");
                        temp1 = temp1.Replace("\r", "");

                        if (temp1.Length > 10)
                        {
                            sim_CICCID = temp1;
                            string final = DateTime.Now.ToString("MM/dd/yyyy h:mm tt,") + module_imei + "," + sim_imei + "," + sim_CICCID + "\n";
                            write_file(final);
                        }
                    }
                    break;
                case 29:
                    if (result.Contains("OK"))
                    {
                        ATCommandState = ATCommandState_NextSucess;
                    }
                    break;
                case 39:
                    if (result.Contains("OK"))
                    {
                        ATCommandState = ATCommandState_NextSucess;
                    }
                    if (result.Contains("+CSQ:"))
                    {
                        string[] digits = Regex.Split(result, @"\D+");
                        CSQ = 0;

                        if (digits[0] != "")
                        {
                            CSQ = int.Parse(digits[0]);
                        }
                        else if (digits[1] != "")
                        {
                            CSQ = int.Parse(digits[1]);
                        }

                        if (CSQ == 99)
                        {
                            CSQ = 0;
                        }
                        if (CSQ == 0)
                        {
                            ATCommandState = ATCommandState_NextFail;
                        }
                    }
                    break;
                case 43:
                    if (result.Contains("OK"))
                    {
                        ATCommandState = ATCommandState_NextSucess;
                    }
                    else if (result.Contains("ERROR"))
                    {
                        ATCommandState = ATCommandState_NextFail;
                    }
                    break;
                default:
                    break;
            }
        }

        #endregion

        #region Tab Command Mode


        string[,] AT_CommandList = new string[,]
        {
            {"AT", "AT Command", "Check OK After receive"},
            {"ATI", "Display product identification information", ""},
            {"AT+CIMI", "Request international mobile subscriber identity",""},
            {"AT+CGSN", "Request product serial number identification", ""},
            {"AT+CGMI", "Request manufacturer identification","Request manufacturer identification"},
            {"AT+CGMM", "Request model identification","This command is used to requests model identification text, which is intended to permit the user of the Module to identify the specific model." },
            {"AT+CRESET", "Reset the module","This command is used to reset the module" },
            {"ATE0", "Disable command echo",""},
            {"ATE1", "Enable command echo",""},
            {"AT+CPIN?", "Check SIM Pin",""},
            {"AT+CREG?", "Network registration","Read Status"},
            {"AT+CPSI?", "Inquiring UE system information","This command is used to return the UE system information"},
            {"AT+CNSMOD?", "Show network system mode","This command is used to return the current network system mode"},
            {"AT+CSQ", "Query signal quality","This command is used to return received signal strength indication <rssi> and channel bit error rate <ber>from the ME. Test command returns values supported by the TA as compound values."},
            {"AT+CFUN?", "Set phone functionality","Read functionality"},
            {"AT+CGACT?", "PDP context activate or deactivate","The write command is used to activate or deactivate the specified PDP context"},
            {"AT+COPS?", "Operator selection","Read Operator"},
            {"ATD0988888888;", "Mobile originated call to dial a number","This command is used to list characters that may be used in a dialling string for making a call or controllingsupplementary services"},
            {"AT+CHUP", "Disconnect existing call","This command is used to disconnect existing call"},
            {"ATA", "Call answer","This command is used to make remote station to go off-hook, e.g. answer an incoming call. If there is no anincoming call and entering this command to TA, it will be return \"NO CARRIER\" to TA"},
            {"AT+CBC", "Read the voltage value of the power supply","This command is used to read the voltage value of the power supply"},
            {"AT+CGPS=1", "Turn on GPS",""},
            {"AT+CGPSINFO", "Read GPS",""}
        };

        const int MAX_CMD = 14;
        List<Button> listCmdButton = new List<Button>();
        List<TextBox> listCmdTxtBox = new List<TextBox>();
        XElement cmdConfig;

        private void AT_Command_Init()
        {
            cmdConfig = XML_Config.XML_ConfigGet(Configuration.config, "Command", "|||||||||||");
            string[] tempCmdConfig = cmdConfig.Value.Split('|');

            int temp = AT_CommandList.Length / 3;
            for (int i = 0; i < temp; i++)
            {
                cb_ATCommand.Items.Add(AT_CommandList[i, 0]);
            }
            cb_ATCommand.SelectedIndex = 0;


            /*  Create list text box    */
            for (int i = 0; i < MAX_CMD; i++)
            {
                Button btn = new Button();
                btn.Text = "Send";
                btn.Location = new Point(280 , 18 + i * 24);
                btn.Size = new Size(70, 22);
                btn.Click += onButtonEvt;

                TextBox txtBox = new TextBox();
                txtBox.Location = new Point(10, 18 + i * 24);
                txtBox.Size = new Size(265, 24);

                if(i < tempCmdConfig.Length)
                {
                    txtBox.Text = tempCmdConfig[i];
                }
                txtBox.TextChanged += onCmdValueChangeEvt;

                userCmd_Group.Controls.Add(btn);
                userCmd_Group.Controls.Add(txtBox);

                listCmdButton.Add(btn);
                listCmdTxtBox.Add(txtBox);
            }
        }
        private void onCmdValueChangeEvt(object sender, EventArgs e)
        {
            string tempS = "";
            for (int j = 0; j < listCmdTxtBox.Count; j++)
            {
                tempS += listCmdTxtBox[j].Text + "|";
            }
            cmdConfig.Value = tempS;
        }

        private void onButtonEvt(object sender, EventArgs e)
        {
            int i = 0;
            Button temp = (Button)sender;
            for (i = 0; i < listCmdButton.Count; i++)
            {
                if (temp.Equals(listCmdButton[i]))
                {
                    ATCommand_Send(listCmdTxtBox[i].Text + "\r\n");
                    break;
                }
            }
        }

        private void cb_ATCommand_SelectedIndexChanged(object sender, EventArgs e)
        {
            txt_ATCommand.Text = cb_ATCommand.Text;

            lb_ATCmdDesc.Text = "";
            int temp = AT_CommandList.Length / 3;
            for (int i = 0; i < temp; i++)
            {
                if (cb_ATCommand.Text == AT_CommandList[i, 0])
                {
                    lb_ATCmdDesc.Text = AT_CommandList[i, 1];
                    lb_ATCmdDesc_Detail.Text = AT_CommandList[i, 2];
                }
            }
        }

        private void btn_Send_Click(object sender, EventArgs e)
        {
            stateMachine = null;
            RxMsgISR = null;
            ATCommandState = 0;
            ATCommand_Send(txt_ATCommand.Text + "\r\n");
        }

        #endregion

        #region Tab Info

        void Info_StateMachine()
        {
            if (ATCommandState < 100)
            {
                AT_Command_StateMachine();

                if (ATCommandState == 99)
                {
                    ATCommandState = 102;
                }
            }
            else
            {
                switch (ATCommandState)
                {
                    case 102:
                        break;
                    case 65535:
                        ConsoleApend("Error Occur\n", Color.Red);
                        ATCommandState = 65536;
                        break;
                    case 65536:
                        break;
                    default:
                        break;
                }
            }
        }
        void Info_MsgRx(byte[] data, int len)
        {
            if (ATCommandState < 100)
            {
                AT_Command_MsgRx(data, len);
            }
            else
            {
                string result = Encoding.UTF8.GetString(data).Replace("\r", "").TrimEnd('\0');
                switch (ATCommandState)
                {
                    case 103:
                        break;
                    default:
                        break;
                }
            }
        }
        private void btn_ReadInfo_Click(object sender, EventArgs e)
        {
            stateMachine = Info_StateMachine;
            RxMsgISR = Info_MsgRx;
            ATCommandState = 0;
        }


        private void eSIM_StateMachine()
        {
            if (ATCommandState < 100)
            {
                AT_Command_StateMachine();

                if (ATCommandState == 99)
                {
                    ATCommandState = 204;
                }
            }
            else
            {
                switch (ATCommandState)
                {
                    case 204:
                        AT_Command_Send_Time("AT+DIALMODE=0\r\n", 205, 206, 65535, 2000);
                        break;
                    case 206:
                        AT_Command_Send_Time("AT$MYCONFIG=\"usbnetmode\",0\r\n", 207, 65536, 65535, 2000);
                        break;
                    case 205:
                    case 207:
                        if ((DateTime.Now - tickSend).TotalSeconds > ATCommandTimeout)
                        {
                            ATCommandState = 255;
                        }
                        break;
                    case 65535:
                        ConsoleApend("Error Occur\n", Color.Red);
                        ATCommandState = 65536;
                        break;
                    case 65536:
                        break;
                    default:
                        ATCommandState = 65535;
                        break;
                }
            }
        }

        private void eSIM_MsgRx(byte[] data, int len)
        {
            if (ATCommandState < 100)
            {
                AT_Command_MsgRx(data, len);
            }
            else
            {
                string result = Encoding.UTF8.GetString(data).Replace("\r", "").TrimEnd('\0');
                switch (ATCommandState)
                {
                    case 205:
                        if (result.Contains("OK"))
                        {
                            ATCommandState = ATCommandState_NextSucess;
                        }
                        break;
                    case 207:
                        if (result.Contains("OK"))
                        {
                            ATCommandState = ATCommandState_NextSucess;
                            btn_reload_Click(null, null);
                        }
                        break;
                    default:
                        break;
                }
            }
        }
        private void btn_usbesim_Click(object sender, EventArgs e)
        {
            if (connected == false) 
            {
                COM_Port_Refesh();
                Com_Connect();
            }
            stateMachine = eSIM_StateMachine;
            RxMsgISR = eSIM_MsgRx;
            ATCommandState = 0;
        }


        private void btn_ReadBatt_Click(object sender, EventArgs e)
        {
            stateMachine = null;
            RxMsgISR = null;
            ATCommandState = 0;
            ATCommand_Send("AT+CBC\r\n");
        }

        private void btn_ReadDeviceModel_Click(object sender, EventArgs e)
        {
            stateMachine = null;
            RxMsgISR = null;
            ATCommandState = 0;
            ATCommand_Send("ATI\r\n");
        }

        private void btn_ReadManufacture_Click(object sender, EventArgs e)
        {
            stateMachine = null;
            RxMsgISR = null;
            ATCommandState = 0;
            ATCommand_Send("AT+CGMI\r\n");
        }

        private void btn_checkPin_Click(object sender, EventArgs e)
        {
            stateMachine = null;
            RxMsgISR = null;
            ATCommandState = 0;
            ATCommand_Send("AT+CPIN?\r\n");
        }

        private void btn_CSQ_Click(object sender, EventArgs e)
        {
            stateMachine = null;
            RxMsgISR = null;
            ATCommandState = 0;
            ATCommand_Send("AT+CSQ\r\n");
        }

        private void btn_ReadIMEI_Click(object sender, EventArgs e)
        {
            stateMachine = null;
            RxMsgISR = null;
            ATCommandState = 0;
            ATCommand_Send("AT+CGSN\r\n");
        }

        private void btn_simimei_Click(object sender, EventArgs e)
        {
            ATCommand_Send("AT+CIMI\r\n");
        }

        private void btn_read_band_Click(object sender, EventArgs e)
        {
            ATCommand_Send("AT+CNBP?\r\n");
        }

        private void btn_enEcho_Click(object sender, EventArgs e)
        {
            stateMachine = null;
            RxMsgISR = null;
            ATCommandState = 0;
            ATCommand_Send("ATE1\r\n");
        }

        private void btn_DisEcho_Click(object sender, EventArgs e)
        {
            stateMachine = null;
            RxMsgISR = null;
            ATCommandState = 0;
            ATCommand_Send("ATE0\r\n");
        }

        private void btn_Reset_Click(object sender, EventArgs e)
        {
            stateMachine = null;
            RxMsgISR = null;
            ATCommandState = 0;
            ATCommand_Send("AT+CRESET\r\n");
        }

        private void btn_callHang_Click(object sender, EventArgs e)
        {
            stateMachine = null;
            RxMsgISR = null;
            ATCommandState = 0;
            ATCommand_Send("AT+CHUP\r\n");
        }

        private void btn_callAns_Click(object sender, EventArgs e)
        {
            stateMachine = null;
            RxMsgISR = null;
            ATCommandState = 0;
            ATCommand_Send("ATA\r\n");
        }

        private void btn_FuncCheck_Click(object sender, EventArgs e)
        {
            stateMachine = null;
            RxMsgISR = null;
            ATCommandState = 0;
            ATCommand_Send("AT+CFUN?\r\n");
        }

        private void btn_FuncOn_Click(object sender, EventArgs e)
        {
            stateMachine = null;
            RxMsgISR = null;
            ATCommandState = 0;
            ATCommand_Send("AT+CFUN=1\r\n");
        }

        private void btn_FunctionOff_Click(object sender, EventArgs e)
        {
            stateMachine = null;
            RxMsgISR = null;
            ATCommandState = 0;
            ATCommand_Send("AT+CFUN=0\r\n");
        }


        private void btn_onGPS_Click(object sender, EventArgs e)
        {
            stateMachine = null;
            RxMsgISR = null;
            ATCommandState = 0;
            ATCommand_Send("AT+CGPS=1\r\n");
        }

        private void btn_readGPS_Click(object sender, EventArgs e)
        {
            stateMachine = null;
            RxMsgISR = null;
            ATCommandState = 0;
            ATCommand_Send("AT+CGPSINFO\r\n");
        }

        private void btn_GPS10s_Click(object sender, EventArgs e)
        {
            stateMachine = null;
            RxMsgISR = null;
            ATCommandState = 0;
            ATCommand_Send("AT+CGPSINFO=10\r\n");
        }

        private void btn_stopGPS_Click(object sender, EventArgs e)
        {
            stateMachine = null;
            RxMsgISR = null;
            ATCommandState = 0;
            ATCommand_Send("AT+CGPSINFO=0\r\n");
        }

        private void btn_LBS_Click(object sender, EventArgs e)
        {
            stateMachine = null;
            RxMsgISR = null;
            ATCommandState = 0;
            ATCommand_Send("AT+CLBS=4\r\n");
        }
        #endregion

        #region Tab SMS
        string SMS_msgSend = "";
        string SMS_phoneNumber = "";
        private void SMS_StateMachine()
        {
            if (ATCommandState < 100)
            {
                AT_Command_StateMachine();

                if (ATCommandState == 99)
                {
                    ATCommandState = 204;
                }
            }
            else
            {
                switch(ATCommandState)
                {
                    case 204:
                        AT_Command_Send_Time("AT+CMGF?\r\n", 205, 206, 65535, 2000);
                        break;
                    case 206:
                        AT_Command_Send_Time("AT+CMGF=1\r\n", 207, 208, 65535, 2000);
                        break;
                    case 208:
                        AT_Command_Send_Time("AT+CSCS=\"GSM\"\r\n", 209, 210, 65535, 2000);
                        break;
                    case 210:
                        AT_Command_Send_Time("AT+CMGS=\""+ SMS_phoneNumber + "\"\r\n", 211, 212, 65535, 2000);
                        break;
                    case 212:
                        if(SMS_msgSend == "")
                        {
                            SMS_msgSend = " ";
                        }
                        AT_Command_Send_Time(SMS_msgSend + "\x1A", 213, 214, 65535, 10000);
                        break;
                    case 214:
                        ConsoleApend("---------------\n SMS Sent", Color.Chocolate);
                        ATCommandState = 65536;
                        break;
                    case 216:
                        ConsoleApend("---------------\n SMS Sent Failed", Color.Red);
                        ATCommandState = 65536;
                        break;
                    case 205:
                    case 207:
                    case 209:
                    case 211:
                    case 213:
                    case 215:
                        if ((DateTime.Now - tickSend).TotalSeconds > ATCommandTimeout)
                        {
                            ATCommandState = 255;
                        }
                        break;
                    case 65535:
                        ConsoleApend("Error Occur\n", Color.Red);
                        ATCommandState = 65536;
                        break;
                    case 65536:
                        break;
                    default:
                        ATCommandState = 65535;
                        break;
                }
            }
        }

        private void SMS_MsgRx(byte[] data, int len)
        {
            if(ATCommandState < 100)
            {
                AT_Command_MsgRx(data, len);
            }
            else
            {
                string result = Encoding.UTF8.GetString(data).Replace("\r", "").TrimEnd('\0');
                switch (ATCommandState)
                {
                    case 205:
                        if(result.Contains("+CMGF: (0-1)"))
                        {
                            ATCommandState = 208;
                        }
                        else if (result.Contains("+CMGF: 1"))
                        {
                            ATCommandState = 208;
                        }
                        else if (result.Contains("+CMGF:"))
                        {
                            ATCommandState = 206;
                        }
                        break;
                    case 207:
                        if (result.Contains("OK"))
                        {
                            ATCommandState = 208;
                        }
                        break;
                    case 209:
                        if (result.Contains("OK"))
                        {
                            ATCommandState = 210;
                        }
                        break;
                    case 211:
                        if (result.Contains(">"))
                        {
                            ATCommandState = 212;
                        }
                        break;
                    case 213:
                        if (result.Contains("OK"))
                        {
                            ATCommandState = 214;
                        }
                        else if (result.Contains("+CMS ERROR:"))
                        {
                            ATCommandState = 216;
                        }
                        break;
                    default:
                        break;
                }
            }
        }
        private void btn_SMS_Click(object sender, EventArgs e)
        {
            stateMachine = SMS_StateMachine;
            RxMsgISR = SMS_MsgRx;
            ATCommandState = 0;

            SMS_msgSend = txt_SMS_Msg.Text;

            SMS_phoneNumber = txt_SMS_Phone.Text;
            SMS_phoneNumber.Replace(" ", "");
            SMS_phoneNumber.Replace("(", "");
            SMS_phoneNumber.Replace(")", "");
        }
        
        #endregion

        #region Tab Voice Call
        private string call_phoneNumber;
        
        private void btn_Call_Click(object sender, EventArgs e)
        {
            call_phoneNumber = txt_callPhone.Text;
            call_phoneNumber.Replace(" ", "");
            call_phoneNumber.Replace("(", "");
            call_phoneNumber.Replace(")", "");

            ATCommand_Send("ATD" + call_phoneNumber + ";\r");
        }

        private void btn_CallHangUp_Click(object sender, EventArgs e)
        {
            ATCommand_Send("AT+CHUP\r\n");
        }

        private void btnAnswer_Click(object sender, EventArgs e)
        {
            ATCommand_Send("ATA\r\n");
        }

        #endregion


        #region Tab MQTT
        string mqtt_Broker = "";
        int mqtt_Port;
        string mqtt_deviceID;
        string mqtt_user;
        string mqtt_pass;
        int mqtt_keepAlive;
        bool mqtt_cleanSession;

        bool mqtt_willflag;
        string mqtt_willTopic;
        int mqtt_willQoS;
        bool mqtt_willRetained;
        string mqtt_willMsg;

        byte[] TCP_Buf_Tx;
        DateTime mqtt_tickPing;

        int mqtt_mode = 0;

        string mqtt_PubTopic;
        string mqtt_PubMsg;
        int mqtt_PubQoS = 0;
        bool mqtt_PubRetained = false;

        string[] mqtt_SubTopic = new string[1];


        bool pendingSub = false;
        byte[] TCP_Buf_Tx_Sub;

        bool pendingPub = false;
        byte[] TCP_Buf_Tx_Pub;

        private void MQTT_TCP_Statemachine()
        {
            if (ATCommandState < 100)
            {
                AT_Command_StateMachine();

                if (ATCommandState == 99)
                {
                    ATCommandState = 304;
                }
            }
            else
            {
                switch (ATCommandState)
                {
                    case 304:
                        AT_Command_Send_Time("AT+NETOPEN?\r\n", 305, 308, 306, 2000);
                        break;
                    case 306:
                        AT_Command_Send_Time("AT+NETOPEN\r\n", 307, 308, 65535, 20000);
                        break;
                    case 308:
                        AT_Command_Send_Time("AT+CIPCLOSE=0\r\n", 309, 310, 65535, 20000);
                        break;
                    case 310:
                        AT_Command_Send_Time("AT+CIPRXGET=1\r\n", 311, 312, 65535, 2000);
                        break;
                    case 312:
                        {
                            string temp = "AT+CIPOPEN=0,\"TCP\",\"" + mqtt_Broker + "\"," + mqtt_Port.ToString() + "\r\n";
                            AT_Command_Send_Time(temp, 313, 314, 65535, 20000);
                        }
                        break;
                    case 314:
                        {
                            string packetATConnect = "AT+CIPSEND=0," + TCP_Buf_Tx.Length + "\r\n";
                            AT_Command_Send_Time(packetATConnect, 315, 316, 65535, 2000);
                            mqtt_tickPing = DateTime.Now;
                        }
                        break;
                    case 316:
                        {
                            AT_Command_Send_Time(TCP_Buf_Tx, TCP_Buf_Tx.Length, 317, 318, 65535, 5000);
                        }
                        break;
                    case 318:
                        AT_Command_Send_Time("AT+CIPRXGET=4,0\r\n", 319, 320, 318, 2000);
                        break;
                    case 320:
                        AT_Command_Send_Time("AT+CIPRXGET=2,0," + RX_BUF_LEN.ToString() + "\r\n", 321, 324, 65535, 2000);
                        break;
                    case 324:
                        ConsoleApend("\n-------------------------\nMQTT Connected\n-------------------------\n", Color.Black);
                        ATCommandState = 322;
                        break;
                    case 322:
                        if (pendingPub)
                        {
                            pendingPub = false;
                            ATCommandState = 336;
                            mqtt_tickPing = DateTime.Now;
                        }
                        else if (pendingSub)
                        {
                            pendingSub = false;
                            ATCommandState = 340;
                            mqtt_tickPing = DateTime.Now;
                        }
                        else if((DateTime.Now - mqtt_tickPing).TotalSeconds > mqtt_keepAlive/2)
                        {
                            ATCommandState = 344;
                            mqtt_tickPing = DateTime.Now;
                        }
                        else
                        {
                            if ((DateTime.Now - tickSend).TotalMilliseconds > 2000)
                            {   
                                AT_Command_Send_Time("AT+CIPRXGET=4,0\r\n", 325, 326, 322, 2000);
                            }
                        }
                        break;

                    case 326:
                        AT_Command_Send_Time("AT+CIPRXGET=2,0," + RX_BUF_LEN.ToString() + "\r\n", 327, 322, 322, 2000);
                        break;
                    case 330:
                        break;
                    case 332:
                        break;
                    case 336:
                        {
                            string packetATConnect = "AT+CIPSEND=0," + TCP_Buf_Tx_Pub.Length + "\r\n";
                            AT_Command_Send_Time(packetATConnect, 337, 338, 65535, 2000);
                        }
                        break;
                    case 338:
                        AT_Command_Send_Time(TCP_Buf_Tx_Pub, TCP_Buf_Tx_Pub.Length, 339, 322, 65535, 5000);
                        break;
                    case 340:
                        {
                            string packetATConnect = "AT+CIPSEND=0," + TCP_Buf_Tx_Sub.Length + "\r\n";
                            AT_Command_Send_Time(packetATConnect, 341, 342, 65535, 2000);
                        }
                        break;
                    case 342:
                        AT_Command_Send_Time(TCP_Buf_Tx_Sub, TCP_Buf_Tx_Sub.Length, 343, 322, 65535, 5000);
                        break;
                    case 344:
                        {
                            MqttMsgPingReq msgPing = new MqttMsgPingReq();
                            string packetATConnect = "AT+CIPSEND=0," + msgPing.GetBytes(4).Length + "\r\n";
                            AT_Command_Send_Time(packetATConnect, 345, 346, 65535, 2000);
                        }
                        break;
                    case 346:
                        {
                            MqttMsgPingReq msgPing = new MqttMsgPingReq();
                            AT_Command_Send_Time(msgPing.GetBytes(4), msgPing.GetBytes(4).Length, 347, 322, 65535, 5000);
                        }
                        break;
                    case 305:
                    case 307:
                    case 309:
                    case 311:
                    case 313:
                    case 315:
                    case 317:
                    case 319:
                    case 321:
                    case 323:
                    case 325:
                    case 327:
                    case 329:
                    case 331:
                    case 333:
                    case 335:
                    case 337:
                    case 339:
                    case 341:
                    case 343:
                    case 345:
                    case 347:
                    case 349:
                        if ((DateTime.Now - tickSend).TotalMilliseconds > ATCommandTimeout)
                        {
                            ATCommandState = ATCommandState_NextFail;
                        }
                        break;

                    case 65535:
                        ConsoleApend("Error Occur\n", Color.Red);
                        ATCommandState = 65536;
                        break;
                    case 65536:
                        break;
                    default:
                        ATCommandState = 65535;
                        break;
                }
            }
        }

        private void MQTT_TCP_MsgRx(byte[] data, int len)
        {
            if (ATCommandState < 100)
            {
                AT_Command_MsgRx(data, len);
            }
            else
            {
                

                string result = Encoding.UTF8.GetString(data).Replace("\r", "").TrimEnd('\0');
                Console.WriteLine("rx: " + result);
                switch (ATCommandState)
                {
                    case 305:
                        if (result.Contains("+NETOPEN: 1"))
                        {
                            ATCommandState = ATCommandState_NextSucess;
                        }
                        else if (result.Contains("+NETOPEN: 0"))
                        {
                            ATCommandState = ATCommandState_NextFail;
                        }
                        break;
                    case 307:
                        if (result.Contains("+NETOPEN: 0"))
                        {
                            ATCommandState = ATCommandState_NextSucess;
                        }
                        break;
                    case 309:
                        if (result.Contains("+CIPCLOSE"))
                        {
                            ATCommandState = ATCommandState_NextSucess;
                        }
                        break;
                    case 311:
                        if (result.Contains("OK"))
                        {
                            ATCommandState = ATCommandState_NextSucess;
                        }
                        break;
                    case 313:
                        if (result.Contains("+CIPOPEN: 0,0"))
                        {
                            ATCommandState = ATCommandState_NextSucess;
                        }
                        break;
                    case 315:
                        if (result.Contains(">"))
                        {
                            ATCommandState = ATCommandState_NextSucess;
                        }
                        break;
                    case 317:
                        if (result.Contains("+CIPSEND:"))
                        {
                            ATCommandState = ATCommandState_NextSucess;
                        }
                        break;
                    case 319:
                        if (result.Contains("+CIPRXGET: 4,0,"))
                        {
                            string avail = result.Substring(result.IndexOf("+CIPRXGET: 4,0,") + 15);
                            avail = Regex.Match(avail, @"\d+").Value;
                            if (Convert.ToInt32(avail) > 0)
                            {
                                ATCommandState = ATCommandState_NextSucess;
                            }
                        }
                        break;
                    case 321:
                        if (result.Contains("+CIPRXGET: 2,0,"))
                        {
                            string avail = result.Substring(result.IndexOf("+CIPRXGET: 2,0,") + 15);

                            if(avail.IndexOf("\n") != -1)
                            {
                                string newBuf = avail.Substring(avail.IndexOf("\n") + 1);

                                avail = avail.Substring(0, avail.IndexOf(','));
                                avail = Regex.Match(avail, @"\d+").Value;

                                int tcp_Avail = Convert.ToInt32(avail);
                                if (tcp_Avail > 0)
                                {
                                    if(newBuf.Length >= tcp_Avail)
                                    {
                                        ATCommandState = ATCommandState_NextSucess;
                                    }
                                }
                            }
                        }
                        break;
                    case 325:
                        if (result.Contains("+CIPRXGET: 4,0,"))
                        {
                            string avail = result.Substring(result.IndexOf("+CIPRXGET: 4,0,") + 15);
                            avail = Regex.Match(avail, @"\d+").Value;
                            if (Convert.ToInt32(avail) > 0)
                            {
                                ATCommandState = ATCommandState_NextSucess;
                            }
                            else
                            {
                                ATCommandState = ATCommandState_NextFail;
                            }    
                        }
                        break;
                    case 327:
                        if (result.Contains("+CIPRXGET: 2,0,"))
                        {
                            string avail = result.Substring(result.IndexOf("+CIPRXGET: 2,0,") + 15);

                            if (avail.IndexOf("\n") != -1)
                            {
                                string newBuf = avail.Substring(avail.IndexOf("\n") + 1);

                                avail = avail.Substring(0, avail.IndexOf(','));
                                avail = Regex.Match(avail, @"\d+").Value;

                                int tcp_Avail = Convert.ToInt32(avail);
                                if (tcp_Avail > 0)
                                {
                                    if (newBuf.Length >= tcp_Avail)
                                    {
                                        ATCommandState = ATCommandState_NextSucess;
                                    }
                                }
                            }
                        }
                        break;
                    case 331:
                        if (result.Contains(">"))
                        {
                            ATCommandState = ATCommandState_NextSucess;
                        }
                        break;
                    case 333:
                        if (result.Contains("+CIPSEND:"))
                        {
                            ATCommandState = ATCommandState_NextSucess;
                        }
                        break;
                    case 337:
                        if (result.Contains(">"))
                        {
                            ATCommandState = ATCommandState_NextSucess;
                        }
                        break;
                    case 339:
                        if (result.Contains("+CIPSEND:"))
                        {
                            ATCommandState = ATCommandState_NextSucess;
                        }
                        break;
                    case 341:
                        if (result.Contains(">"))
                        {
                            ATCommandState = ATCommandState_NextSucess;
                        }
                        break;
                    case 343:
                        if (result.Contains("+CIPSEND:"))
                        {
                            ATCommandState = ATCommandState_NextSucess;
                        }
                        break;
                    case 345:
                        if (result.Contains(">"))
                        {
                            ATCommandState = ATCommandState_NextSucess;
                        }
                        break;
                    case 347:
                        if (result.Contains("+CIPSEND:"))
                        {
                            ATCommandState = ATCommandState_NextSucess;
                        }
                        break;
                    default:
                        break;
                }
            }
        }

        private void MQTT_AT_Statemachine()
        {

            if (ATCommandState < 100)
            {
                AT_Command_StateMachine();

                if (ATCommandState == 99)
                {
                    ATCommandState = 270;
                }
            }
            else
            {
                switch (ATCommandState)
                {
                    
                    case 390:
                        AT_Command_Send_Time("AT+CSSLCFG=\"sslversion\",0,4\r\n", 391, 392, 65535, 2000);
                        break;
                    case 392:
                        if(mqtt_mode == 2)
                        {
                            AT_Command_Send_Time("AT+CSSLCFG=\"authmode\",0,0\r\n", 393, 400, 65535, 2000);
                        }
                        else if(mqtt_mode == 3)
                        {
                            AT_Command_Send_Time("AT+CSSLCFG=\"authmode\",0,1\r\n", 393, 400, 65535, 2000);
                        }
                        else if(mqtt_mode == 4)
                        {
                            AT_Command_Send_Time("AT+CSSLCFG=\"authmode\",0,2\r\n", 393, 400, 65535, 2000);
                        }
                        break;
                    // load CA File
                    case 400:
                        if (mqtt_mode == 2)
                        {
                            ATCommandState = 450;
                        }
                        else
                        {
                            string buffer = File.ReadAllText(CAFile, Encoding.ASCII);
                            string temp = "AT+CCERTDOWN=\"CA.pem\"," + buffer.Length.ToString() + "\r\n";
                            AT_Command_Send_Time(temp, 401, 402, 65535, 5000);
                        }
                        break;
                    case 402:
                        {
                            string buffer = File.ReadAllText(CAFile, Encoding.ASCII);
                            AT_Command_Send_Time(buffer, 403, 404, 65535, 2000);
                        }
                        break;
                    case 404:
                        if (mqtt_mode == 3)
                        {
                            AT_Command_Send_Time("AT+CSSLCFG=\"cacert\",0,\"CA.pem\"\r\n", 405, 450, 65535, 2000);
                        }
                        else if(mqtt_mode == 4)
                        {
                            AT_Command_Send_Time("AT+CSSLCFG=\"cacert\",0,\"CA.pem\"\r\n", 405, 406, 65535, 2000);
                        }
                        break;
                    case 406:
                        {
                            string buffer = File.ReadAllText(ClientCertFile, Encoding.ASCII);
                            string temp = "AT+CCERTDOWN=\"cert.pem\"," + buffer.Length.ToString() + "\r\n";
                            AT_Command_Send_Time(temp, 407, 408, 65535, 5000);
                        }
                        break;
                    case 408:
                        {
                            string buffer = File.ReadAllText(ClientCertFile, Encoding.ASCII);
                            AT_Command_Send_Time(buffer, 409, 410, 65535, 2000);
                        }
                        break;
                    case 410:
                        AT_Command_Send_Time("AT+CSSLCFG=\"clientcert\",0,\"cert.pem\"\r\n", 411, 412, 65535, 2000);
                        break;

                    case 412:
                        {
                            string buffer = File.ReadAllText(ClientKeyFile, Encoding.ASCII);
                            string temp = "AT+CCERTDOWN=\"key.pem\"," + buffer.Length.ToString() + "\r\n";
                            AT_Command_Send_Time(temp, 413, 414, 65535, 5000);
                        }
                        break;
                    case 414:
                        {
                            string buffer = File.ReadAllText(ClientKeyFile, Encoding.ASCII);
                            AT_Command_Send_Time(buffer, 415, 416, 65535, 2000);
                        }
                        break;
                    case 416:
                        AT_Command_Send_Time("AT+CSSLCFG=\"clientkey\",0,\"key.pem\"\r\n", 417, 450, 65535, 2000);
                        break;
                    case 450:
                        {
                            string temp = "AT+CMQTTACCQ=0,\"" + mqtt_deviceID + "\",1\r\n";
                            AT_Command_Send_Time(temp, 307, 308, 65535, 2000);
                        }
                        break;
                    case 270:
                        AT_Command_Send_Time("AT+CMQTTDISC=0,60\r\n", 271, 280, 65535, 10000);
                        break;
                    case 280:
                        AT_Command_Send_Time("AT+CMQTTREL=0\r\n", 281, 290, 65535, 5000);
                        break;
                    case 290:
                        AT_Command_Send_Time("AT+CMQTTSTOP\r\n", 291, 300, 65535, 5000);
                        break;
                    case 300:
                        AT_Command_Send_Time("AT+CMQTTSTART\r\n", 301, 306, 65535, 25000);
                        break;

                    case 306:
                        if(mqtt_mode == 1)
                        {
                            string temp = "AT+CMQTTACCQ=0,\"" + mqtt_deviceID + "\",0\r\n";
                            AT_Command_Send_Time(temp, 307, 308, 65535, 2000);
                        }
                        else
                        {
                            ATCommandState = 390;
                        } 
                        break;
                    case 308:
                        if(mqtt_willflag)
                        {
                            string temp = "AT+CMQTTWILLTOPIC=0," + mqtt_willTopic.Length + "\r\n";
                            AT_Command_Send_Time(temp, 309, 310, 65535, 2000);
                        }
                        else
                        {
                            ATCommandState = 330;
                        }
                        break;
                    case 310:
                        AT_Command_Send_Time(mqtt_willTopic, 311, 312, 65535, 2000);
                        break;
                    case 312:
                        {
                            string temp = "AT+CMQTTWILLMSG=0," + mqtt_willMsg.Length + "," + mqtt_willQoS.ToString() + "\r\n";
                            AT_Command_Send_Time(temp, 313, 314, 65535, 2000);
                        }
                        break;
                    case 314:
                        AT_Command_Send_Time(mqtt_willMsg, 315, 330, 65535, 10000);
                        break;
                    case 330:
                        {
                            string temp = "AT+CMQTTCONNECT=0,\"tcp://" + mqtt_Broker + ":" + mqtt_Port.ToString() + "\"";
                            temp += "," + mqtt_keepAlive.ToString();
                            temp += mqtt_cleanSession ? ",1" : ",0";
                            if((mqtt_user != "") && (mqtt_pass != ""))
                            {
                                temp += ",\"" + mqtt_user + "\"";
                                temp +=",\"" + mqtt_pass + "\"";
                            }
                            temp += "\r\n";

                            AT_Command_Send_Time(temp, 331, 332, 65535, 5000);
                        }
                        break;
                    case 332:
                        ConsoleApend("-------------------------\nMQTT Connected\n-------------------------\n", Color.Black);
                        ATCommandState = 340;
                        break;
                    case 340:
                        if(pendingPub)
                        {
                            pendingPub = false;
                            ATCommandState = 360;
                        }
                        else if(pendingSub)
                        {
                            pendingSub = false;
                            ATCommandState = 350;
                        }
                        break;
                    case 350:
                        {
                            string temp = "AT+CMQTTSUBTOPIC=0," + mqtt_SubTopic[0].Length + ",1\r\n";
                            AT_Command_Send_Time(temp, 351, 352, 65535, 2000);
                        }
                        break;
                    case 352:
                        {
                            AT_Command_Send_Time(mqtt_SubTopic[0], 353, 354, 65535, 2000);
                        }
                        break;
                    case 354:
                        {
                            AT_Command_Send_Time("AT+CMQTTSUB=0\r\n", 355, 340, 65535, 5000);
                        }
                        break;
                    case 360:
                        {
                            string temp = "AT+CMQTTTOPIC=0," + mqtt_PubTopic.Length + "\r\n";
                            AT_Command_Send_Time(temp, 361, 362, 65535, 2000);
                        }
                        break;
                    case 362:
                        {
                            AT_Command_Send_Time(mqtt_PubTopic, 363, 364, 65535, 2000);
                        }
                        break;
                    case 364:
                        {
                            string temp = "AT+CMQTTPAYLOAD=0," + mqtt_PubMsg.Length + "\r\n";
                            AT_Command_Send_Time(temp, 365, 366, 65535, 2000);
                        }
                        break;
                    case 366:
                        {
                            AT_Command_Send_Time(mqtt_PubMsg, 367, 368, 65535, 2000);
                        }
                        break;
                    case 368:
                        {
                            string temp = "AT+CMQTTPUB=0," + mqtt_PubQoS.ToString() + ",60," + (mqtt_PubRetained?"1":"0") + "\r\n";
                            AT_Command_Send_Time(temp, 369, 340, 65535, 5000);
                        }
                        break;
                    case 271:
                    case 281:
                    case 291:
                    case 301:
                    case 303:
                    case 305:
                    case 307:
                    case 309:
                    case 311:
                    case 313:
                    case 315:
                    case 331:
                    case 351:
                    case 353:
                    case 361:
                    case 363:
                    case 365:
                    case 367:
                    case 369:
                    case 371:
                    case 373:
                    case 391:
                    case 393:
                    case 401:
                    case 403:
                    case 405:
                    case 407:
                    case 409:
                    case 411:
                    case 413:
                    case 415:
                    case 417:
                    case 419:
                    case 421:
                    case 423:

                        if ((DateTime.Now - tickSend).TotalMilliseconds > ATCommandTimeout)
                        {
                            ATCommandState = ATCommandState_NextFail;
                        }
                        break;
                    case 65535:
                        ConsoleApend("Error Occur\n", Color.Red);
                        ATCommandState = 65536;
                        break;
                    case 65536:
                        break;
                    default:
                        ATCommandState = 65535;
                        break;
                }
            }
        }

        private void MQTT_AT_MsgRx(byte[] data, int len)
        {
            if (ATCommandState < 100)
            {
                AT_Command_MsgRx(data, len);
            }
            else
            {
                
                string result = Encoding.UTF8.GetString(data).Replace("\r", "").TrimEnd('\0');
                switch (ATCommandState)
                {
                    case 391:
                        if (result.Contains("OK"))
                        {
                            ATCommandState = ATCommandState_NextSucess;
                        }
                        break;
                    case 393:
                        if (result.Contains("OK"))
                        {
                            ATCommandState = ATCommandState_NextSucess;
                        }
                        break;
                    case 401:
                        if (result.Contains(">"))
                        {
                            ATCommandState = ATCommandState_NextSucess;
                        }
                        break;
                    case 403:
                        if (result.Contains("OK"))
                        {
                            ATCommandState = ATCommandState_NextSucess;
                        }
                        break;
                    case 405:
                        if (result.Contains("OK"))
                        {
                            ATCommandState = ATCommandState_NextSucess;
                        }
                        break;
                    case 407:
                        if (result.Contains(">"))
                        {
                            ATCommandState = ATCommandState_NextSucess;
                        }
                        break;
                    case 409:
                        if (result.Contains("OK"))
                        {
                            ATCommandState = ATCommandState_NextSucess;
                        }
                        break;
                    case 411:
                        if (result.Contains("OK"))
                        {
                            ATCommandState = ATCommandState_NextSucess;
                        }
                        break;

                    case 413:
                        if (result.Contains(">"))
                        {
                            ATCommandState = ATCommandState_NextSucess;
                        }
                        break;
                    case 415:
                        if (result.Contains("OK"))
                        {
                            ATCommandState = ATCommandState_NextSucess;
                        }
                        break;
                    case 417:
                        if (result.Contains("OK"))
                        {
                            ATCommandState = ATCommandState_NextSucess;
                        }
                        break;



                    case 271:
                        if (result.Contains("+CMQTTDISC:"))
                        {
                            ATCommandState = ATCommandState_NextSucess;
                        }
                        else if (result.Contains("ERROR"))
                        {
                            ATCommandState = ATCommandState_NextSucess;
                        }
                        break;
                    case 281:
                        if (result.Contains("OK"))
                        {
                            ATCommandState = ATCommandState_NextSucess;
                        }
                        else if (result.Contains("ERROR"))
                        {
                            ATCommandState = ATCommandState_NextSucess;
                        }
                        break;
                    case 291:
                        if (result.Contains("OK"))
                        {
                            ATCommandState = ATCommandState_NextSucess;
                        }
                        else if (result.Contains("ERROR"))
                        {
                            ATCommandState = ATCommandState_NextSucess;
                        }
                        break;
                    case 301:
                        if (result.Contains("+CMQTTSTART: 0"))
                        {
                            ATCommandState = ATCommandState_NextSucess;
                        }
                        break;
                    case 303:
                        if (result.Contains("OK"))
                        {
                            ATCommandState = ATCommandState_NextSucess;
                        }
                        else if (result.Contains("ERROR"))
                        {
                            ATCommandState = ATCommandState_NextSucess;
                        }
                        break;
                    case 307:
                        if (result.Contains("OK"))
                        {
                            ATCommandState = ATCommandState_NextSucess;
                        }
                        break;
                    case 309:
                        if (result.Contains(">"))
                        {
                            ATCommandState = ATCommandState_NextSucess;
                        }
                        break;
                    case 311:
                        if (result.Contains("OK"))
                        {
                            ATCommandState = ATCommandState_NextSucess;
                        }
                        break;
                    case 313:
                        if (result.Contains(">"))
                        {
                            ATCommandState = ATCommandState_NextSucess;
                        }
                        break;
                    case 315:
                        if (result.Contains("OK"))
                        {
                            ATCommandState = ATCommandState_NextSucess;
                        }
                        break;
                    case 331:
                        if(result.Contains("+CMQTTCONNECT: 0,0"))
                        {
                            ATCommandState = ATCommandState_NextSucess;
                        }
                        break;
                    case 351:
                        if (result.Contains(">"))
                        {
                            ATCommandState = ATCommandState_NextSucess;
                        }
                        break;
                    case 353:
                        if (result.Contains("OK"))
                        {
                            ATCommandState = ATCommandState_NextSucess;
                        }
                        break;
                    case 355:
                        if (result.Contains("OK"))
                        {
                            ATCommandState = ATCommandState_NextSucess;
                        }
                        break;

                    case 361:
                        if (result.Contains(">"))
                        {
                            ATCommandState = ATCommandState_NextSucess;
                        }
                        break;
                    case 363:
                        if (result.Contains("OK"))
                        {
                            ATCommandState = ATCommandState_NextSucess;
                        }
                        break;
                    case 365:
                        if (result.Contains(">"))
                        {
                            ATCommandState = ATCommandState_NextSucess;
                        }
                        break;
                    case 367:
                        if (result.Contains("OK"))
                        {
                            ATCommandState = ATCommandState_NextSucess;
                        }
                        break;
                    case 369:
                        if (result.Contains("+CMQTTPUB:"))
                        {
                            ATCommandState = ATCommandState_NextSucess;
                        }
                        break;
                    default:
                        break;
                }
            }
        }

        string CAFile;
        string ClientCertFile;
        string ClientKeyFile;

        private void btn_MQTTConnect_Click(object sender, EventArgs e)
        {
            if(cb_MQTTMode.Text.Contains("TCP-MQTT"))
            {
                mqtt_mode = 0;
                ATCommandState = 0;
                stateMachine = MQTT_TCP_Statemachine;
                RxMsgISR = MQTT_TCP_MsgRx;
            }
            else if (cb_MQTTMode.Text.Contains("MQTTS"))
            {
                stateMachine = null;
                RxMsgISR = null;
                ATCommandState = 65535;

                if (!check_mqtt_CAFile.Checked)
                {
                    mqtt_mode = 2;
                    ATCommandState = 0;
                    stateMachine = MQTT_AT_Statemachine;
                    RxMsgISR = MQTT_AT_MsgRx;
                }
                else
                {
                    if (File.Exists(txt_mqtt_CAFile.Text))
                    {
                        CAFile = txt_mqtt_CAFile.Text;

                        if(!check_mqtt_CertFile.Checked)
                        {
                            mqtt_mode = 3;
                            ATCommandState = 0;
                            stateMachine = MQTT_AT_Statemachine;
                            RxMsgISR = MQTT_AT_MsgRx;
                        }
                        else
                        {
                            if (File.Exists(txt_mqtt_CertFile.Text) && File.Exists(txt_mqtt_KeyFile.Text))
                            {
                                ClientCertFile = txt_mqtt_CertFile.Text;
                                ClientKeyFile = txt_mqtt_KeyFile.Text;

                                mqtt_mode = 4;
                                ATCommandState = 0;
                                stateMachine = MQTT_AT_Statemachine;
                                RxMsgISR = MQTT_AT_MsgRx;
                            }
                            else
                            {
                                ConsoleApend("File Cert or Key Not valid!!!!", Color.Red);
                            }
                        }
                    }
                    else
                    {
                        ConsoleApend("File CA Not valid!!!!", Color.Red);
                    }
                }
            }
            else if (cb_MQTTMode.Text.Contains("MQTT"))
            {
                mqtt_mode = 1;
                ATCommandState = 0;
                stateMachine = MQTT_AT_Statemachine;
                RxMsgISR = MQTT_AT_MsgRx;
            }

            mqtt_Broker = txt_MQTT_broker.Text;
            mqtt_Port = int.Parse(txt_MQTT_Port.Text);
            if(txt_MQTT_deviceID.Text == "")
            {
                btn_MQTT_genID_Click(null, null);
            }
            mqtt_deviceID = txt_MQTT_deviceID.Text;
            mqtt_keepAlive = int.Parse(txt_MQTT_KeepAlive.Text);
            mqtt_cleanSession = checked_MQTT_cleansession.Checked;

            mqtt_willflag = check_MQTT_willFlag.Checked;
            mqtt_willTopic = txt_MQTT_willTopic.Text;
            mqtt_willMsg = txt_MQTT_willmsg.Text;
            mqtt_willQoS = 1;
            mqtt_willRetained = check_MQTT_retained.Checked;
            mqtt_user = txt_MQTT_user.Text;
            mqtt_pass = txt_MQTT_pass.Text;

            if (mqtt_mode == 0)
            { 
                MqttMsgConnect msgConnect = new MqttMsgConnect(mqtt_deviceID, mqtt_user, mqtt_pass, mqtt_willRetained,
                                    (byte)mqtt_willQoS, mqtt_willflag, mqtt_willTopic, mqtt_willMsg, mqtt_cleanSession,
                                    (ushort)mqtt_keepAlive, 4);

                TCP_Buf_Tx = msgConnect.GetBytes(4);
            }
        }


        private void btn_MQTTStop_Click(object sender, EventArgs e)
        {
            ATCommandState = 0;
            stateMachine = null;
            RxMsgISR = null;

            ConsoleApend("Stoped!!!!", Color.Black);
        }

        private void btn_MQTT_genID_Click(object sender, EventArgs e)
        {
            string temp = Guid.NewGuid().ToString().Replace("-", "").Substring(0, 16);
            txt_MQTT_deviceID.Text = temp;
        }

        private void btn_MQTTSub_Click(object sender, EventArgs e)
        {
            if(txt_MQTT_SubTopic.Text != "")
            {
                pendingSub = true;
                mqtt_SubTopic[0] = txt_MQTT_SubTopic.Text;
                byte[] QoS = new byte[] { 0 };

                if (mqtt_mode == 0)
                {
                    MqttMsgSubscribe msgSub = new MqttMsgSubscribe(mqtt_SubTopic, QoS);
                    msgSub.MessageId = 1;
                    TCP_Buf_Tx_Sub = msgSub.GetBytes(4);
                }
            }
        }

        private void btn_MQTT_pub_Click(object sender, EventArgs e)
        {
            if (txt_MQTT_PubTopic.Text != "")
            {
                pendingPub = true;
                mqtt_PubMsg = txt_MQTT_pubMsg.Text;
                mqtt_PubTopic = txt_MQTT_PubTopic.Text;
                mqtt_PubQoS = 1;
                mqtt_PubRetained = checked_Pub_Retained.Checked;

                if(mqtt_mode == 0)
                {
                    MqttMsgPublish msgPublish = new MqttMsgPublish(mqtt_PubTopic, Encoding.UTF8.GetBytes(mqtt_PubMsg), false, (byte)mqtt_PubQoS, mqtt_PubRetained);
                    msgPublish.MessageId = 1;
                    TCP_Buf_Tx_Pub = msgPublish.GetBytes(4);
                }
            }
        }

        #endregion

        private void cb_MQTTMode_SelectedIndexChanged(object sender, EventArgs e)
        {
            if(cb_MQTTMode.Text == "TCP-MQTT")
            {
                if(txt_MQTT_Port.Text != "1883")
                {
                    txt_MQTT_Port.Text = "1883";
                }
            }else if(cb_MQTTMode.Text == "MQTT")
            {
                if (txt_MQTT_Port.Text != "1883")
                {
                    txt_MQTT_Port.Text = "1883";
                }
            }
            else if (cb_MQTTMode.Text == "MQTTS")
            {
                if (txt_MQTT_Port.Text != "8883")
                {
                    txt_MQTT_Port.Text = "8883";
                }
            }
        }

        private void check_mqtt_CertFile_CheckedChanged(object sender, EventArgs e)
        {
            check_mqtt_KeyFile.Checked = check_mqtt_CertFile.Checked;
        }

        private void check_mqtt_KeyFile_CheckedChanged(object sender, EventArgs e)
        {
            check_mqtt_CertFile.Checked = check_mqtt_KeyFile.Checked;
        }

        private void check_mqtt_CAFile_CheckedChanged(object sender, EventArgs e)
        {
            if (!check_mqtt_CAFile.Checked)
            {
                check_mqtt_CertFile.Checked = false;
                check_mqtt_KeyFile.Checked = false;
            }
        }

        #region 7020E

        private void MQTT_AT_MsgRx_7020(byte[] data, int len)
        {
            if (ATCommandState < 100)
            {
                AT_Command_MsgRx(data, len);
            }
            else
            {
                string result = Encoding.UTF8.GetString(data).Replace("\r", "").TrimEnd('\0');
                switch (ATCommandState)
                {
                    case 271:
                        if (result.Contains("OK"))
                        {
                            ATCommandState = ATCommandState_NextSucess;
                        }
                        if (result.Contains("ERROR"))
                        {
                            ATCommandState = ATCommandState_NextSucess;
                        }
                        break;
                    case 273:
                        if (result.Contains("OK"))
                        {
                            ATCommandState = ATCommandState_NextSucess;
                        }
                        break;
                    case 281:
                        if (result.Contains("OK"))
                        {
                            ATCommandState = ATCommandState_NextSucess;
                        }
                        break;
                    case 283:
                        if (result.Contains("OK"))
                        {
                            ATCommandState = ATCommandState_NextSucess;
                        }
                        break;
                    case 291:
                        if (result.Contains("OK"))
                        {
                            ATCommandState = ATCommandState_NextSucess;
                        }
                        if (result.Contains("ERROR"))
                        {
                            ATCommandState = ATCommandState_NextSucess;
                        }
                        break;
                    case 301:
                        if (result.Contains("OK"))
                        {
                            ATCommandState = ATCommandState_NextSucess;
                        }
                        if (result.Contains("ERROR"))
                        {
                            ATCommandState = ATCommandState_NextSucess;
                        }
                        break;
                    default:
                        break;
                }
            }
        }
        private void MQTT_AT_Statemachine_7020()
        {
            if (ATCommandState < 100)
            {
                AT_Command_StateMachine();

                if (ATCommandState == 99)
                {
                    ATCommandState = 270;
                }
            }
            else
            {
                switch (ATCommandState)
                {
                    case 270:
                        AT_Command_Send_Time("AT+CMQDISCON=0\r\n", 271, 272, 65535, 10000);
                        break;
                    case 272:
                        AT_Command_Send_Time("AT+CREVHEX=0\r\n", 273, 280, 65535, 2000);
                        break;
                    case 280:
                        AT_Command_Send_Time("AT+CMQNEW=\"" + mqtt_Broker + "\",\"" + mqtt_Port +  "\",12000,100\r\n", 281, 282, 65535, 10000);
                        break;
                    case 282:
                        {
                            string mqtt_con = "";
                            if ((mqtt_pass != "") && (mqtt_user != ""))
                            {
                                mqtt_con = "AT+CMQCON=0,4,\"" + mqtt_deviceID + "\"," + mqtt_keepAlive + (mqtt_cleanSession ? ",1" : ",0") + ",0," + mqtt_user + "," + mqtt_pass + "\r\n";
                            }
                            else
                            {
                                mqtt_con = "AT+CMQCON=0,4,\"" + mqtt_deviceID + "\"," + mqtt_keepAlive + (mqtt_cleanSession ? ",1" : ",0") + ",0\r\n";
                            }
                            AT_Command_Send_Time(mqtt_con, 283, 284, 65535, 20000);
                        }
                        break;
                    case 284:
                        if (pendingPub)
                        {
                            pendingPub = false;
                            ATCommandState = 290;
                        }
                        else if (pendingSub)
                        {
                            pendingSub = false;
                            ATCommandState = 300;
                        }
                        break;
                    case 290:
                        {
                            //byte[] ba = Encoding.Default.GetBytes(mqtt_PubMsg);
                            //var hexString = BitConverter.ToString(ba);
                            //hexString = hexString.Replace("-", "");

                            string hexString = mqtt_PubMsg;

                            string temp = "AT+CMQPUB=0,\"" + mqtt_PubTopic + "\"," + mqtt_PubQoS +"," + (mqtt_PubRetained?"1":"0") + ",0," + hexString.Length + ",\"" + hexString + "\"\r\n";
                            AT_Command_Send_Time(temp, 291, 284, 65535, 2000);
                        }
                        break;
                    case 300:
                        {
                            string temp = "AT+CMQSUB=0,\"" + mqtt_SubTopic[0] + "\",1\r\n";
                            AT_Command_Send_Time(temp, 301, 284, 65535, 2000);
                        }
                        break;
                    case 271:
                    case 273:
                    case 281:
                    case 283:
                    case 291:
                    case 301:
                    case 303:
                    case 305:
                    case 307:
                    case 309:
                    case 311:
                    case 313:
                    case 315:
                    case 331:
                    case 351:
                    case 353:
                    case 361:
                    case 363:
                    case 365:
                    case 367:
                    case 369:
                    case 371:
                    case 373:
                    case 391:
                    case 393:
                    case 401:
                    case 403:
                    case 405:
                    case 407:
                    case 409:
                    case 411:
                    case 413:
                    case 415:
                    case 417:
                    case 419:
                    case 421:
                    case 423:

                        if ((DateTime.Now - tickSend).TotalMilliseconds > ATCommandTimeout)
                        {
                            ATCommandState = ATCommandState_NextFail;
                        }
                        break;
                    case 65535:
                        ConsoleApend("Error Occur\n", Color.Red);
                        ATCommandState = 65536;
                        break;
                    case 65536:
                        break;
                    default:
                        ATCommandState = 65535;
                        break;
                }
            }
        }
        private void btn_MQTTConnect_7020_Click(object sender, EventArgs e)
        {
            ATCommandState = 0;
            stateMachine = MQTT_AT_Statemachine_7020;
            RxMsgISR = MQTT_AT_MsgRx_7020;

            mqtt_Broker = txt_MQTT_broker_7020.Text;
            mqtt_Port = int.Parse(txt_MQTT_Port_7020.Text);
            if (txt_MQTT_deviceID_7020.Text == "")
            {
                btn_MQTT_genID_7020_Click(null, null);
            }
            mqtt_deviceID = txt_MQTT_deviceID_7020.Text;
            mqtt_keepAlive = int.Parse(txt_MQTT_KeepAlive_7020.Text);
            mqtt_cleanSession = checked_MQTT_cleansession_7020.Checked;

            mqtt_willflag = false;
            //mqtt_willTopic = txt_MQTT_willTopic.Text;
            //mqtt_willMsg = txt_MQTT_willmsg.Text;
            //mqtt_willQoS = 1;
            //mqtt_willRetained = check_MQTT_retained.Checked;
            mqtt_user = txt_MQTT_user_7020.Text;
            mqtt_pass = txt_MQTT_pass_7020.Text;
        }

        private void btn_MQTT_genID_7020_Click(object sender, EventArgs e)
        {
            string temp = Guid.NewGuid().ToString().Replace("-", "").Substring(0, 16);
            txt_MQTT_deviceID_7020.Text = temp;
        }

        private void btn_MQTTSub_7020_Click(object sender, EventArgs e)
        {
            if (txt_MQTT_SubTopic_7020.Text != "")
            {
                pendingSub = true;
                mqtt_SubTopic[0] = txt_MQTT_SubTopic_7020.Text;
            }
        }

        private void button4_Click(object sender, EventArgs e)
        {
            if (txt_MQTT_PubTopic_7020.Text != "")
            {
                pendingPub = true;
                mqtt_PubMsg = txt_MQTT_pubMsg_7020.Text;
                mqtt_PubTopic = txt_MQTT_PubTopic_7020.Text;
                mqtt_PubQoS = 1;
                mqtt_PubRetained = checked_Pub_Retained_7020.Checked;
            }
        }






        #endregion

        private void btn_reload_Click(object sender, EventArgs e)
        {
            System.Diagnostics.Process.Start(Application.ExecutablePath); // to start new instance of application
            this.Close(); //to turn off current app
        }

        private void quectel_btn_rst_Click(object sender, EventArgs e)
        {
            stateMachine = null;
            RxMsgISR = null;
            ATCommandState = 0;
            ATCommand_Send("AT+CFUN=1,1\r\n");
        }

        private void qt_gps_on_Click(object sender, EventArgs e)
        {
            stateMachine = null;
            RxMsgISR = null;
            ATCommandState = 0;
            ATCommand_Send("AT+QGPS=1\r\n");
        }

        private void qt_enable_agps_Click(object sender, EventArgs e)
        {
            stateMachine = null;
            RxMsgISR = null;
            ATCommandState = 0;
            ATCommand_Send("AT+QAGPS=1\r\n");
        }

        private void button6_Click(object sender, EventArgs e)
        {
            stateMachine = null;
            RxMsgISR = null;
            ATCommandState = 0;
            ATCommand_Send("AT+QGPSGNMEA=\"RMC\"\r\n");
        }

        private void qt_gps_loc_Click(object sender, EventArgs e)
        {
            stateMachine = null;
            RxMsgISR = null;
            ATCommandState = 0;
            ATCommand_Send("AT+QGPSLOC=0\r\n");
        }

        private void lynq_rst_Click(object sender, EventArgs e)
        {
            stateMachine = null;
            RxMsgISR = null;
            ATCommandState = 0;
            ATCommand_Send("AT+RESET\r\n");
        }

        private void lynq_lbs_Click(object sender, EventArgs e)
        {
            stateMachine = null;
            RxMsgISR = null;
            ATCommandState = 0;
            ATCommand_Send("AT+GTPOS=2\r\n");
        }

        private void lynq_lbs_enable_Click(object sender, EventArgs e)
        {
            stateMachine = null;
            RxMsgISR = null;
            ATCommandState = 0;
            ATCommand_Send("AT+GTPOS=1\r\n");
        }

        private void lynq_gps_on_Click(object sender, EventArgs e)
        {
            stateMachine = null;
            RxMsgISR = null;
            ATCommandState = 0;
            ATCommand_Send("AT+MGPSC=1\r\n");
        }

        private void lynq_gps_start_Click(object sender, EventArgs e)
        {
            stateMachine = null;
            RxMsgISR = null;
            ATCommandState = 0;
            ATCommand_Send("AT+GPSINIT=1\r\n");
        }

        private void lynq_gps_off_Click(object sender, EventArgs e)
        {
            stateMachine = null;
            RxMsgISR = null;
            ATCommandState = 0;
            ATCommand_Send("AT+MGPSC=0\r\n");
        }
    }
}
