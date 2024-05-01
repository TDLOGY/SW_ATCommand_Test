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

    public class SerialCom
    {
        private Action<byte[], int> funcRxCallback;
        private SerialPort sp = null;
        public SerialCom(Action<byte[], int> rxCallback)
        {
            funcRxCallback = rxCallback;
        }

        public void Write(byte[] buffer, int offset, int count)
        {
            try { 
                sp.Write(buffer, offset, count);
            }
            catch (Exception ex)
            {
                Console.WriteLine("<<< catch : " + ex.ToString());
            }
}

        public bool Set_Port(string port)
        {
            if(sp.IsOpen)
            {
                return false;
            }

            sp.PortName = port;
            return true;
        }

        public bool Set_Baudrate(int baudrate)
        {
            if (sp.IsOpen)
            {
                return false;
            }

            sp.BaudRate = baudrate;
            return true;
        }

        public bool OpenCOM(string port, int baudrate)
        {
            CloseCOM();
            try
            {
                if(sp == null)
                {

                    sp = new SerialPort();
                }
                sp.ReadTimeout = 50;
                sp.PortName = port;
                sp.StopBits = StopBits.One;
                sp.BaudRate = baudrate;
                sp.DataReceived += new SerialDataReceivedEventHandler(this.DataReceivedHandler);
                sp.Open();
            }
            catch (Exception ex)
            {
                Console.WriteLine("<<< catch : " + ex.ToString());
            }
            return sp.IsOpen;
        }

        public bool OpenCOM(COMPortSetup setup)
        {
            return OpenCOM(setup.Port, setup.baudRate);
        }

        public void CloseCOM()
        {
            if (sp == null) return;
            try
            {
                sp.DtrEnable = false;
                sp.RtsEnable = false;
                sp.DiscardInBuffer();
                sp.DiscardOutBuffer();
                sp.Close();
            }
            catch (Exception ex)
            {
                Console.WriteLine("<<< catch : " + ex.ToString());
            }
        }

        public void Flush_rx()
        {
            sp.DiscardInBuffer();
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
                        if(funcRxCallback != null)
                        {
                            funcRxCallback(bytes, bytes.Length);
                        }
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
                catch (System.IO.IOException)
                {
                    exit = true;
                }
                //finally
                //{
                //    exit = true;
                //}
            } while (!exit);
        }
    }
}
