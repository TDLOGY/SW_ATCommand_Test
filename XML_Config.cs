using System;
using System.Collections.Generic;
using System.Linq;
using System.Xml.Linq;
using System.IO;

namespace XML_Configuration
{
    public class XML_Config
    {
        public XElement config;
        private string configFilepath = "";

        public XML_Config(string filePath)
        {
            configFilepath = filePath;
            try
            {
                if (File.Exists(configFilepath))
                {
                    config = XElement.Load($"{configFilepath}");
                }
            }
            catch
            { }

            if(config == null)
            {
                config = new XElement("Configuration");
                XML_Config_Update();
            }

            config.Changed += new EventHandler<XObjectChangeEventArgs>(
                (sender, cea) =>
                {
                    XML_Config_Update();
                }
            );
        }

        public void XML_Config_Update()
        {
            try
            {
                config.Save(configFilepath);
            }
            catch { }
        }

        public static XElement XML_ConfigGet(XElement parent, string Name, string defaultValue)
        {
            XElement xe = parent.Element(Name);
            if(xe == null)
            {
                xe = new XElement(Name);
                xe.SetValue(defaultValue);

                parent.Add(xe);
            }
            return xe;
        }
    }
}