using System;
using System.Collections.Generic;
using System.IO;
using System.IO.Ports;
using System.Management;
using System.Text;

namespace COMPort
{
    internal class ProcessConnection
    {
        public static ConnectionOptions ProcessConnectionOptions()
        {
            ConnectionOptions options = new ConnectionOptions();
            options.Impersonation = ImpersonationLevel.Impersonate;
            options.Authentication = AuthenticationLevel.Default;
            options.EnablePrivileges = true;
            return options;
        }

        public static ManagementScope ConnectionScope(string machineName, ConnectionOptions options, string path)
        {
            ManagementScope connectScope = new ManagementScope();
            connectScope.Path = new ManagementPath(@"\\" + machineName + path);
            connectScope.Options = options;
            connectScope.Connect();
            return connectScope;
        }
    }

    public class COMPortSetup
    {
        public string Port;
        public int baudRate;
    }

    public class COMPortInfo
    {
        public string Name { get; set; }
        public string Description { get; set; }
        public COMPortInfo() { }

        public static List<COMPortInfo> GetCOMPortsInfo()
        {
            List<COMPortInfo> comPortInfoList = new List<COMPortInfo>();

            ConnectionOptions options = ProcessConnection.ProcessConnectionOptions();
            ManagementScope connectionScope = ProcessConnection.ConnectionScope(Environment.MachineName, options, @"\root\CIMV2");

            ObjectQuery objectQuery = new ObjectQuery("SELECT * FROM Win32_PnPEntity WHERE ConfigManagerErrorCode = 0");
            ManagementObjectSearcher comPortSearcher = new ManagementObjectSearcher(connectionScope, objectQuery);

            using (comPortSearcher)
            {
                string caption = null;
                foreach (ManagementObject obj in comPortSearcher.Get())
                {
                    if (obj != null)
                    {
                        object captionObj = obj["Caption"];
                        if (captionObj != null)
                        {
                            caption = captionObj.ToString();
                            if (caption.Contains("(COM"))
                            {
                                COMPortInfo comPortInfo = new COMPortInfo();
                                comPortInfo.Name = caption.Substring(caption.LastIndexOf("(COM")).Replace("(", string.Empty).Replace(")",
                                                                     string.Empty);
                                comPortInfo.Description = caption;
                                comPortInfoList.Add(comPortInfo);
                            }
                        }
                    }
                }
            }
            return comPortInfoList;
        }
    }

    public class SerialCom:SerialPort
    {
        private Action<byte[], int> funcRxCallback;
        public SerialCom(Action<byte[], int> rxCallback)
        {
            funcRxCallback = rxCallback;
            StopBits = StopBits.One;

            if(rxCallback != null)
            {
                DataReceived += new SerialDataReceivedEventHandler(DataReceivedHandler);
            }
        }

        public bool Set_Port(string port)
        {
            if(IsOpen)
            {
                return false;
            }

            PortName = port;
            return true;
        }

        public bool Set_Baudrate(int baudrate)
        {
            if (IsOpen)
            {
                return false;
            }

            BaudRate = baudrate;
            return true;
        }

        public bool OpenCOM(string port, int baudrate)
        {
            PortName = port;
            BaudRate = baudrate;
            try
            {
                Open();
            }
            catch { }
            return IsOpen;
        }

        public bool OpenCOM(COMPortSetup setup)
        {
            PortName = setup.Port;
            BaudRate = setup.baudRate;

            CloseCOM();
            try
            {
                Open();
                ReadTimeout = 50;
            }
            catch { }
            return IsOpen;
        }

        public void CloseCOM()
        {
            if(IsOpen)
            {
                try
                {
                    DiscardInBuffer();
                    Close();
                }
                catch {  }
            }
        }

        public void Flush_rx()
        {
            DiscardInBuffer();
        }

        private void DataReceivedHandler(
                    object sender,
                    SerialDataReceivedEventArgs e)
        {
            SerialPort sp = (SerialPort)sender;
            bool exit = false;
            do
            {
                try
                {
                    string temp = sp.ReadLine();
                    if(temp.Length > 0)
                    {
                        byte[] bytes = Encoding.ASCII.GetBytes(temp + "\n");
                        funcRxCallback(bytes, bytes.Length);
                    }
                }
                catch (TimeoutException) {
                    try
                    {
                        Console.WriteLine("TimeoutException");
                        string temp = sp.ReadExisting();
                        if(temp.Length > 0)
                        {
                            Console.WriteLine(temp);
                            byte[] bytes = Encoding.ASCII.GetBytes(temp);
                            funcRxCallback(bytes, bytes.Length);
                        }
                        else
                        {
                            exit = true;
                        }
                    }
                    catch
                    {
                        exit = true;
                    }
                }
            } while (!exit);
        }
    }
}
