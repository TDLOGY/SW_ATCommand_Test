namespace SerialTest
{
    partial class FormMain
    {
        /// <summary>
        /// Required designer variable.
        /// </summary>
        private System.ComponentModel.IContainer components = null;

        /// <summary>
        /// Clean up any resources being used.
        /// </summary>
        /// <param name="disposing">true if managed resources should be disposed; otherwise, false.</param>
        protected override void Dispose(bool disposing)
        {
            if (disposing && (components != null))
            {
                components.Dispose();
            }
            base.Dispose(disposing);
        }

        #region Windows Form Designer generated code

        /// <summary>
        /// Required method for Designer support - do not modify
        /// the contents of this method with the code editor.
        /// </summary>
        private void InitializeComponent()
        {
            System.ComponentModel.ComponentResourceManager resources = new System.ComponentModel.ComponentResourceManager(typeof(FormMain));
            this.console = new System.Windows.Forms.RichTextBox();
            this.connect = new System.Windows.Forms.Button();
            this.groupConsole = new System.Windows.Forms.GroupBox();
            this.btnClrConsole = new System.Windows.Forms.Button();
            this.backgroundWorker1 = new System.ComponentModel.BackgroundWorker();
            this.listBaud = new System.Windows.Forms.ComboBox();
            this.listCOM = new System.Windows.Forms.ComboBox();
            this.label2 = new System.Windows.Forms.Label();
            this.label1 = new System.Windows.Forms.Label();
            this.btn_Refresh = new System.Windows.Forms.Button();
            this.groupBox1 = new System.Windows.Forms.GroupBox();
            this.statusStrip1 = new System.Windows.Forms.StatusStrip();
            this.st_connection = new System.Windows.Forms.ToolStripStatusLabel();
            this.st_Manufacture = new System.Windows.Forms.ToolStripStatusLabel();
            this.st_DeviceModel = new System.Windows.Forms.ToolStripStatusLabel();
            this.toolStripStatusLabel1 = new System.Windows.Forms.ToolStripStatusLabel();
            this.tab_about = new System.Windows.Forms.TabPage();
            this.label26 = new System.Windows.Forms.Label();
            this.tab_TCP_MQTT = new System.Windows.Forms.TabPage();
            this.groupBox4 = new System.Windows.Forms.GroupBox();
            this.label20 = new System.Windows.Forms.Label();
            this.checked_Pub_Retained = new System.Windows.Forms.CheckBox();
            this.label19 = new System.Windows.Forms.Label();
            this.cb_Pub_QoS = new System.Windows.Forms.ComboBox();
            this.label18 = new System.Windows.Forms.Label();
            this.txt_MQTT_pubMsg = new System.Windows.Forms.RichTextBox();
            this.btn_MQTT_pub = new System.Windows.Forms.Button();
            this.label11 = new System.Windows.Forms.Label();
            this.txt_MQTT_PubTopic = new System.Windows.Forms.TextBox();
            this.btn_MQTTSub = new System.Windows.Forms.Button();
            this.label10 = new System.Windows.Forms.Label();
            this.txt_MQTT_SubTopic = new System.Windows.Forms.TextBox();
            this.groupBox3 = new System.Windows.Forms.GroupBox();
            this.label22 = new System.Windows.Forms.Label();
            this.label21 = new System.Windows.Forms.Label();
            this.txt_MQTT_pass = new System.Windows.Forms.TextBox();
            this.txt_MQTT_user = new System.Windows.Forms.TextBox();
            this.btn_MQTT_genID = new System.Windows.Forms.Button();
            this.txt_MQTT_KeepAlive = new System.Windows.Forms.TextBox();
            this.label17 = new System.Windows.Forms.Label();
            this.label16 = new System.Windows.Forms.Label();
            this.checked_MQTT_cleansession = new System.Windows.Forms.CheckBox();
            this.label15 = new System.Windows.Forms.Label();
            this.check_MQTT_retained = new System.Windows.Forms.CheckBox();
            this.txt_MQTT_willmsg = new System.Windows.Forms.RichTextBox();
            this.label14 = new System.Windows.Forms.Label();
            this.txt_MQTT_willTopic = new System.Windows.Forms.TextBox();
            this.label13 = new System.Windows.Forms.Label();
            this.label12 = new System.Windows.Forms.Label();
            this.txt_MQTT_deviceID = new System.Windows.Forms.TextBox();
            this.label9 = new System.Windows.Forms.Label();
            this.check_MQTT_willFlag = new System.Windows.Forms.CheckBox();
            this.groupBox2 = new System.Windows.Forms.GroupBox();
            this.btn_MQTTStop = new System.Windows.Forms.Button();
            this.check_mqtt_KeyFile = new System.Windows.Forms.CheckBox();
            this.check_mqtt_CertFile = new System.Windows.Forms.CheckBox();
            this.check_mqtt_CAFile = new System.Windows.Forms.CheckBox();
            this.txt_mqtt_KeyFile = new System.Windows.Forms.TextBox();
            this.txt_mqtt_CertFile = new System.Windows.Forms.TextBox();
            this.label25 = new System.Windows.Forms.Label();
            this.label24 = new System.Windows.Forms.Label();
            this.label23 = new System.Windows.Forms.Label();
            this.txt_mqtt_CAFile = new System.Windows.Forms.TextBox();
            this.btn_MQTTConnect = new System.Windows.Forms.Button();
            this.cb_MQTTMode = new System.Windows.Forms.ComboBox();
            this.label7 = new System.Windows.Forms.Label();
            this.txt_MQTT_broker = new System.Windows.Forms.TextBox();
            this.label8 = new System.Windows.Forms.Label();
            this.txt_MQTT_Port = new System.Windows.Forms.TextBox();
            this.tab_SMSCall = new System.Windows.Forms.TabPage();
            this.groupBox7 = new System.Windows.Forms.GroupBox();
            this.label4 = new System.Windows.Forms.Label();
            this.txt_SMS_Phone = new System.Windows.Forms.TextBox();
            this.btn_SMS = new System.Windows.Forms.Button();
            this.label5 = new System.Windows.Forms.Label();
            this.txt_SMS_Msg = new System.Windows.Forms.RichTextBox();
            this.groupBox6 = new System.Windows.Forms.GroupBox();
            this.txt_callPhone = new System.Windows.Forms.TextBox();
            this.label6 = new System.Windows.Forms.Label();
            this.btnAnswer = new System.Windows.Forms.Button();
            this.btn_Call = new System.Windows.Forms.Button();
            this.btn_CallHangUp = new System.Windows.Forms.Button();
            this.tab_cmd = new System.Windows.Forms.TabPage();
            this.lb_ATCmdDesc_Detail = new System.Windows.Forms.Label();
            this.lb_ATCmdDesc = new System.Windows.Forms.Label();
            this.btn_Send = new System.Windows.Forms.Button();
            this.userCmd_Group = new System.Windows.Forms.GroupBox();
            this.txt_ATCommand = new System.Windows.Forms.TextBox();
            this.cb_ATCommand = new System.Windows.Forms.ComboBox();
            this.label3 = new System.Windows.Forms.Label();
            this.tab_Info = new System.Windows.Forms.TabPage();
            this.groupBox12 = new System.Windows.Forms.GroupBox();
            this.button6 = new System.Windows.Forms.Button();
            this.lynq_lbs = new System.Windows.Forms.Button();
            this.lynq_gps_on = new System.Windows.Forms.Button();
            this.lynq_start_gps = new System.Windows.Forms.Button();
            this.lynq_rst = new System.Windows.Forms.Button();
            this.groupBox11 = new System.Windows.Forms.GroupBox();
            this.qt_gps_on = new System.Windows.Forms.Button();
            this.qt_enable_agps = new System.Windows.Forms.Button();
            this.qt_gps_rmc = new System.Windows.Forms.Button();
            this.qt_gps_loc = new System.Windows.Forms.Button();
            this.quectel_btn_rst = new System.Windows.Forms.Button();
            this.groupBox10 = new System.Windows.Forms.GroupBox();
            this.btn_onGPS = new System.Windows.Forms.Button();
            this.btn_readLBS = new System.Windows.Forms.Button();
            this.btn_readGPS = new System.Windows.Forms.Button();
            this.btn_read_band = new System.Windows.Forms.Button();
            this.btn_GPS10s = new System.Windows.Forms.Button();
            this.btn_stopGPS = new System.Windows.Forms.Button();
            this.btn_Reset = new System.Windows.Forms.Button();
            this.btn_reload = new System.Windows.Forms.Button();
            this.btn_usbesim = new System.Windows.Forms.Button();
            this.btn_simimei = new System.Windows.Forms.Button();
            this.btn_FunctionOff = new System.Windows.Forms.Button();
            this.btn_FuncOn = new System.Windows.Forms.Button();
            this.btn_FuncCheck = new System.Windows.Forms.Button();
            this.btn_ReadBatt = new System.Windows.Forms.Button();
            this.btn_callAns = new System.Windows.Forms.Button();
            this.btn_callHang = new System.Windows.Forms.Button();
            this.btn_DisEcho = new System.Windows.Forms.Button();
            this.btn_enEcho = new System.Windows.Forms.Button();
            this.btn_ReadIMEI = new System.Windows.Forms.Button();
            this.btn_CSQ = new System.Windows.Forms.Button();
            this.btn_checkPin = new System.Windows.Forms.Button();
            this.btn_ReadDeviceModel = new System.Windows.Forms.Button();
            this.btn_ReadInfo = new System.Windows.Forms.Button();
            this.btn_MQTT_pub_7020 = new System.Windows.Forms.TabControl();
            this.tab7020E = new System.Windows.Forms.TabPage();
            this.groupBox9 = new System.Windows.Forms.GroupBox();
            this.label41 = new System.Windows.Forms.Label();
            this.checked_Pub_Retained_7020 = new System.Windows.Forms.CheckBox();
            this.label42 = new System.Windows.Forms.Label();
            this.cb_Pub_QoS_7020 = new System.Windows.Forms.ComboBox();
            this.label43 = new System.Windows.Forms.Label();
            this.txt_MQTT_pubMsg_7020 = new System.Windows.Forms.RichTextBox();
            this.button4 = new System.Windows.Forms.Button();
            this.label44 = new System.Windows.Forms.Label();
            this.txt_MQTT_PubTopic_7020 = new System.Windows.Forms.TextBox();
            this.btn_MQTTSub_7020 = new System.Windows.Forms.Button();
            this.label45 = new System.Windows.Forms.Label();
            this.txt_MQTT_SubTopic_7020 = new System.Windows.Forms.TextBox();
            this.groupBox8 = new System.Windows.Forms.GroupBox();
            this.label27 = new System.Windows.Forms.Label();
            this.checked_MQTT_cleansession_7020 = new System.Windows.Forms.CheckBox();
            this.label32 = new System.Windows.Forms.Label();
            this.label33 = new System.Windows.Forms.Label();
            this.txt_MQTT_pass_7020 = new System.Windows.Forms.TextBox();
            this.txt_MQTT_user_7020 = new System.Windows.Forms.TextBox();
            this.btn_MQTT_genID_7020 = new System.Windows.Forms.Button();
            this.txt_MQTT_KeepAlive_7020 = new System.Windows.Forms.TextBox();
            this.label34 = new System.Windows.Forms.Label();
            this.txt_MQTT_deviceID_7020 = new System.Windows.Forms.TextBox();
            this.label40 = new System.Windows.Forms.Label();
            this.groupBox5 = new System.Windows.Forms.GroupBox();
            this.btn_MQTTStop_7020 = new System.Windows.Forms.Button();
            this.btn_MQTTConnect_7020 = new System.Windows.Forms.Button();
            this.label30 = new System.Windows.Forms.Label();
            this.txt_MQTT_broker_7020 = new System.Windows.Forms.TextBox();
            this.label31 = new System.Windows.Forms.Label();
            this.txt_MQTT_Port_7020 = new System.Windows.Forms.TextBox();
            this.lynq_gps_off = new System.Windows.Forms.Button();
            this.groupConsole.SuspendLayout();
            this.groupBox1.SuspendLayout();
            this.statusStrip1.SuspendLayout();
            this.tab_about.SuspendLayout();
            this.tab_TCP_MQTT.SuspendLayout();
            this.groupBox4.SuspendLayout();
            this.groupBox3.SuspendLayout();
            this.groupBox2.SuspendLayout();
            this.tab_SMSCall.SuspendLayout();
            this.groupBox7.SuspendLayout();
            this.groupBox6.SuspendLayout();
            this.tab_cmd.SuspendLayout();
            this.tab_Info.SuspendLayout();
            this.groupBox12.SuspendLayout();
            this.groupBox11.SuspendLayout();
            this.groupBox10.SuspendLayout();
            this.btn_MQTT_pub_7020.SuspendLayout();
            this.tab7020E.SuspendLayout();
            this.groupBox9.SuspendLayout();
            this.groupBox8.SuspendLayout();
            this.groupBox5.SuspendLayout();
            this.SuspendLayout();
            // 
            // console
            // 
            this.console.EnableAutoDragDrop = true;
            this.console.Font = new System.Drawing.Font("Microsoft Sans Serif", 7.8F, System.Drawing.FontStyle.Bold, System.Drawing.GraphicsUnit.Point, ((byte)(0)));
            this.console.Location = new System.Drawing.Point(8, 23);
            this.console.Margin = new System.Windows.Forms.Padding(4);
            this.console.Name = "console";
            this.console.Size = new System.Drawing.Size(501, 713);
            this.console.TabIndex = 1;
            this.console.Text = "";
            // 
            // connect
            // 
            this.connect.Location = new System.Drawing.Point(376, 53);
            this.connect.Margin = new System.Windows.Forms.Padding(4);
            this.connect.Name = "connect";
            this.connect.Size = new System.Drawing.Size(101, 28);
            this.connect.TabIndex = 2;
            this.connect.Text = "Connect";
            this.connect.UseVisualStyleBackColor = true;
            this.connect.Click += new System.EventHandler(this.Connect_Click);
            // 
            // groupConsole
            // 
            this.groupConsole.Controls.Add(this.btnClrConsole);
            this.groupConsole.Controls.Add(this.console);
            this.groupConsole.Location = new System.Drawing.Point(502, 3);
            this.groupConsole.Margin = new System.Windows.Forms.Padding(4);
            this.groupConsole.Name = "groupConsole";
            this.groupConsole.Padding = new System.Windows.Forms.Padding(4);
            this.groupConsole.Size = new System.Drawing.Size(517, 780);
            this.groupConsole.TabIndex = 4;
            this.groupConsole.TabStop = false;
            this.groupConsole.Text = "Console";
            // 
            // btnClrConsole
            // 
            this.btnClrConsole.Location = new System.Drawing.Point(409, 744);
            this.btnClrConsole.Margin = new System.Windows.Forms.Padding(4);
            this.btnClrConsole.Name = "btnClrConsole";
            this.btnClrConsole.Size = new System.Drawing.Size(100, 28);
            this.btnClrConsole.TabIndex = 2;
            this.btnClrConsole.Text = "Clear";
            this.btnClrConsole.UseVisualStyleBackColor = true;
            this.btnClrConsole.Click += new System.EventHandler(this.btnClrConsole_Click);
            // 
            // listBaud
            // 
            this.listBaud.FormattingEnabled = true;
            this.listBaud.Location = new System.Drawing.Point(64, 53);
            this.listBaud.Margin = new System.Windows.Forms.Padding(4);
            this.listBaud.Name = "listBaud";
            this.listBaud.Size = new System.Drawing.Size(140, 24);
            this.listBaud.TabIndex = 9;
            this.listBaud.SelectedIndexChanged += new System.EventHandler(this.listBaud_SelectedIndexChanged);
            // 
            // listCOM
            // 
            this.listCOM.FormattingEnabled = true;
            this.listCOM.Location = new System.Drawing.Point(64, 25);
            this.listCOM.Margin = new System.Windows.Forms.Padding(4);
            this.listCOM.Name = "listCOM";
            this.listCOM.Size = new System.Drawing.Size(413, 24);
            this.listCOM.TabIndex = 8;
            this.listCOM.SelectedIndexChanged += new System.EventHandler(this.listCOM_SelectedIndexChanged);
            // 
            // label2
            // 
            this.label2.AutoSize = true;
            this.label2.Font = new System.Drawing.Font("Microsoft Sans Serif", 7.8F, System.Drawing.FontStyle.Regular, System.Drawing.GraphicsUnit.Point, ((byte)(0)));
            this.label2.Location = new System.Drawing.Point(10, 56);
            this.label2.Margin = new System.Windows.Forms.Padding(4, 0, 4, 0);
            this.label2.Name = "label2";
            this.label2.Size = new System.Drawing.Size(49, 17);
            this.label2.TabIndex = 7;
            this.label2.Text = "Speed";
            // 
            // label1
            // 
            this.label1.AutoSize = true;
            this.label1.Font = new System.Drawing.Font("Microsoft Sans Serif", 7.8F, System.Drawing.FontStyle.Regular, System.Drawing.GraphicsUnit.Point, ((byte)(0)));
            this.label1.Location = new System.Drawing.Point(9, 28);
            this.label1.Margin = new System.Windows.Forms.Padding(4, 0, 4, 0);
            this.label1.Name = "label1";
            this.label1.Size = new System.Drawing.Size(34, 17);
            this.label1.TabIndex = 6;
            this.label1.Text = "Port";
            // 
            // btn_Refresh
            // 
            this.btn_Refresh.Location = new System.Drawing.Point(268, 53);
            this.btn_Refresh.Margin = new System.Windows.Forms.Padding(4);
            this.btn_Refresh.Name = "btn_Refresh";
            this.btn_Refresh.Size = new System.Drawing.Size(100, 28);
            this.btn_Refresh.TabIndex = 10;
            this.btn_Refresh.Text = "Refesh";
            this.btn_Refresh.UseVisualStyleBackColor = true;
            this.btn_Refresh.Click += new System.EventHandler(this.btn_Refresh_Click);
            // 
            // groupBox1
            // 
            this.groupBox1.Controls.Add(this.listCOM);
            this.groupBox1.Controls.Add(this.btn_Refresh);
            this.groupBox1.Controls.Add(this.connect);
            this.groupBox1.Controls.Add(this.listBaud);
            this.groupBox1.Controls.Add(this.label1);
            this.groupBox1.Controls.Add(this.label2);
            this.groupBox1.Location = new System.Drawing.Point(7, 3);
            this.groupBox1.Name = "groupBox1";
            this.groupBox1.Size = new System.Drawing.Size(488, 89);
            this.groupBox1.TabIndex = 11;
            this.groupBox1.TabStop = false;
            this.groupBox1.Text = "Connection";
            // 
            // statusStrip1
            // 
            this.statusStrip1.AllowDrop = true;
            this.statusStrip1.BackColor = System.Drawing.SystemColors.GradientActiveCaption;
            this.statusStrip1.ImageScalingSize = new System.Drawing.Size(20, 20);
            this.statusStrip1.Items.AddRange(new System.Windows.Forms.ToolStripItem[] {
            this.st_connection,
            this.st_Manufacture,
            this.st_DeviceModel,
            this.toolStripStatusLabel1});
            this.statusStrip1.Location = new System.Drawing.Point(0, 787);
            this.statusStrip1.Name = "statusStrip1";
            this.statusStrip1.Size = new System.Drawing.Size(1041, 26);
            this.statusStrip1.TabIndex = 12;
            this.statusStrip1.Text = "statusStrip1";
            // 
            // st_connection
            // 
            this.st_connection.AutoSize = false;
            this.st_connection.Name = "st_connection";
            this.st_connection.Size = new System.Drawing.Size(145, 20);
            this.st_connection.Text = "Status: Disconnected";
            this.st_connection.TextAlign = System.Drawing.ContentAlignment.TopLeft;
            // 
            // st_Manufacture
            // 
            this.st_Manufacture.AutoSize = false;
            this.st_Manufacture.Name = "st_Manufacture";
            this.st_Manufacture.Size = new System.Drawing.Size(200, 20);
            this.st_Manufacture.Text = "Manufacture:";
            this.st_Manufacture.TextAlign = System.Drawing.ContentAlignment.MiddleLeft;
            // 
            // st_DeviceModel
            // 
            this.st_DeviceModel.AutoSize = false;
            this.st_DeviceModel.Name = "st_DeviceModel";
            this.st_DeviceModel.Size = new System.Drawing.Size(220, 20);
            this.st_DeviceModel.Text = "Device Model:";
            this.st_DeviceModel.TextAlign = System.Drawing.ContentAlignment.MiddleLeft;
            // 
            // toolStripStatusLabel1
            // 
            this.toolStripStatusLabel1.ImageAlign = System.Drawing.ContentAlignment.MiddleRight;
            this.toolStripStatusLabel1.Name = "toolStripStatusLabel1";
            this.toolStripStatusLabel1.Size = new System.Drawing.Size(224, 20);
            this.toolStripStatusLabel1.Text = "linhkienthuduc.com | tdlogy.com";
            // 
            // tab_about
            // 
            this.tab_about.Controls.Add(this.label26);
            this.tab_about.Location = new System.Drawing.Point(4, 25);
            this.tab_about.Name = "tab_about";
            this.tab_about.Size = new System.Drawing.Size(484, 657);
            this.tab_about.TabIndex = 6;
            this.tab_about.Text = "About";
            this.tab_about.UseVisualStyleBackColor = true;
            // 
            // label26
            // 
            this.label26.BackColor = System.Drawing.Color.WhiteSmoke;
            this.label26.Font = new System.Drawing.Font("Microsoft Sans Serif", 10.2F, System.Drawing.FontStyle.Regular, System.Drawing.GraphicsUnit.Point, ((byte)(0)));
            this.label26.Location = new System.Drawing.Point(9, 17);
            this.label26.Margin = new System.Windows.Forms.Padding(4, 0, 4, 0);
            this.label26.Name = "label26";
            this.label26.Size = new System.Drawing.Size(464, 209);
            this.label26.TabIndex = 11;
            this.label26.Text = resources.GetString("label26.Text");
            this.label26.TextAlign = System.Drawing.ContentAlignment.MiddleLeft;
            // 
            // tab_TCP_MQTT
            // 
            this.tab_TCP_MQTT.Controls.Add(this.groupBox4);
            this.tab_TCP_MQTT.Controls.Add(this.groupBox3);
            this.tab_TCP_MQTT.Controls.Add(this.groupBox2);
            this.tab_TCP_MQTT.Location = new System.Drawing.Point(4, 25);
            this.tab_TCP_MQTT.Name = "tab_TCP_MQTT";
            this.tab_TCP_MQTT.Size = new System.Drawing.Size(484, 657);
            this.tab_TCP_MQTT.TabIndex = 5;
            this.tab_TCP_MQTT.Text = "TCP-MQTT";
            this.tab_TCP_MQTT.UseVisualStyleBackColor = true;
            // 
            // groupBox4
            // 
            this.groupBox4.Controls.Add(this.label20);
            this.groupBox4.Controls.Add(this.checked_Pub_Retained);
            this.groupBox4.Controls.Add(this.label19);
            this.groupBox4.Controls.Add(this.cb_Pub_QoS);
            this.groupBox4.Controls.Add(this.label18);
            this.groupBox4.Controls.Add(this.txt_MQTT_pubMsg);
            this.groupBox4.Controls.Add(this.btn_MQTT_pub);
            this.groupBox4.Controls.Add(this.label11);
            this.groupBox4.Controls.Add(this.txt_MQTT_PubTopic);
            this.groupBox4.Controls.Add(this.btn_MQTTSub);
            this.groupBox4.Controls.Add(this.label10);
            this.groupBox4.Controls.Add(this.txt_MQTT_SubTopic);
            this.groupBox4.Location = new System.Drawing.Point(4, 412);
            this.groupBox4.Name = "groupBox4";
            this.groupBox4.Size = new System.Drawing.Size(469, 240);
            this.groupBox4.TabIndex = 23;
            this.groupBox4.TabStop = false;
            this.groupBox4.Text = "Subscribe/Publish";
            // 
            // label20
            // 
            this.label20.AutoSize = true;
            this.label20.Font = new System.Drawing.Font("Microsoft Sans Serif", 7.8F, System.Drawing.FontStyle.Regular, System.Drawing.GraphicsUnit.Point, ((byte)(0)));
            this.label20.Location = new System.Drawing.Point(207, 94);
            this.label20.Margin = new System.Windows.Forms.Padding(4, 0, 4, 0);
            this.label20.Name = "label20";
            this.label20.Size = new System.Drawing.Size(65, 17);
            this.label20.TabIndex = 33;
            this.label20.Text = "Retained";
            // 
            // checked_Pub_Retained
            // 
            this.checked_Pub_Retained.AutoSize = true;
            this.checked_Pub_Retained.CheckAlign = System.Drawing.ContentAlignment.MiddleRight;
            this.checked_Pub_Retained.Location = new System.Drawing.Point(322, 95);
            this.checked_Pub_Retained.Name = "checked_Pub_Retained";
            this.checked_Pub_Retained.Size = new System.Drawing.Size(18, 17);
            this.checked_Pub_Retained.TabIndex = 32;
            this.checked_Pub_Retained.UseVisualStyleBackColor = true;
            // 
            // label19
            // 
            this.label19.AutoSize = true;
            this.label19.Font = new System.Drawing.Font("Microsoft Sans Serif", 7.8F, System.Drawing.FontStyle.Regular, System.Drawing.GraphicsUnit.Point, ((byte)(0)));
            this.label19.Location = new System.Drawing.Point(11, 94);
            this.label19.Margin = new System.Windows.Forms.Padding(4, 0, 4, 0);
            this.label19.Name = "label19";
            this.label19.Size = new System.Drawing.Size(36, 17);
            this.label19.TabIndex = 36;
            this.label19.Text = "QoS";
            // 
            // cb_Pub_QoS
            // 
            this.cb_Pub_QoS.FormattingEnabled = true;
            this.cb_Pub_QoS.Items.AddRange(new object[] {
            "0",
            "1"});
            this.cb_Pub_QoS.Location = new System.Drawing.Point(96, 91);
            this.cb_Pub_QoS.Margin = new System.Windows.Forms.Padding(4);
            this.cb_Pub_QoS.Name = "cb_Pub_QoS";
            this.cb_Pub_QoS.Size = new System.Drawing.Size(77, 24);
            this.cb_Pub_QoS.TabIndex = 33;
            this.cb_Pub_QoS.Text = "1";
            // 
            // label18
            // 
            this.label18.AutoSize = true;
            this.label18.Font = new System.Drawing.Font("Microsoft Sans Serif", 7.8F, System.Drawing.FontStyle.Regular, System.Drawing.GraphicsUnit.Point, ((byte)(0)));
            this.label18.Location = new System.Drawing.Point(8, 122);
            this.label18.Margin = new System.Windows.Forms.Padding(4, 0, 4, 0);
            this.label18.Name = "label18";
            this.label18.Size = new System.Drawing.Size(65, 17);
            this.label18.TabIndex = 32;
            this.label18.Text = "Message";
            // 
            // txt_MQTT_pubMsg
            // 
            this.txt_MQTT_pubMsg.Location = new System.Drawing.Point(96, 122);
            this.txt_MQTT_pubMsg.Name = "txt_MQTT_pubMsg";
            this.txt_MQTT_pubMsg.Size = new System.Drawing.Size(368, 112);
            this.txt_MQTT_pubMsg.TabIndex = 32;
            this.txt_MQTT_pubMsg.Text = "linhkienthuduc.com";
            // 
            // btn_MQTT_pub
            // 
            this.btn_MQTT_pub.Location = new System.Drawing.Point(368, 62);
            this.btn_MQTT_pub.Margin = new System.Windows.Forms.Padding(4);
            this.btn_MQTT_pub.Name = "btn_MQTT_pub";
            this.btn_MQTT_pub.Size = new System.Drawing.Size(94, 28);
            this.btn_MQTT_pub.TabIndex = 35;
            this.btn_MQTT_pub.Text = "Publish";
            this.btn_MQTT_pub.UseVisualStyleBackColor = true;
            this.btn_MQTT_pub.Click += new System.EventHandler(this.btn_MQTT_pub_Click);
            // 
            // label11
            // 
            this.label11.AutoSize = true;
            this.label11.Font = new System.Drawing.Font("Microsoft Sans Serif", 7.8F, System.Drawing.FontStyle.Regular, System.Drawing.GraphicsUnit.Point, ((byte)(0)));
            this.label11.Location = new System.Drawing.Point(8, 62);
            this.label11.Margin = new System.Windows.Forms.Padding(4, 0, 4, 0);
            this.label11.Name = "label11";
            this.label11.Size = new System.Drawing.Size(43, 17);
            this.label11.TabIndex = 33;
            this.label11.Text = "Topic";
            // 
            // txt_MQTT_PubTopic
            // 
            this.txt_MQTT_PubTopic.Location = new System.Drawing.Point(95, 62);
            this.txt_MQTT_PubTopic.Name = "txt_MQTT_PubTopic";
            this.txt_MQTT_PubTopic.Size = new System.Drawing.Size(247, 22);
            this.txt_MQTT_PubTopic.TabIndex = 34;
            // 
            // btn_MQTTSub
            // 
            this.btn_MQTTSub.Location = new System.Drawing.Point(369, 26);
            this.btn_MQTTSub.Margin = new System.Windows.Forms.Padding(4);
            this.btn_MQTTSub.Name = "btn_MQTTSub";
            this.btn_MQTTSub.Size = new System.Drawing.Size(94, 28);
            this.btn_MQTTSub.TabIndex = 32;
            this.btn_MQTTSub.Text = "Subscribe";
            this.btn_MQTTSub.UseVisualStyleBackColor = true;
            this.btn_MQTTSub.Click += new System.EventHandler(this.btn_MQTTSub_Click);
            // 
            // label10
            // 
            this.label10.AutoSize = true;
            this.label10.Font = new System.Drawing.Font("Microsoft Sans Serif", 7.8F, System.Drawing.FontStyle.Regular, System.Drawing.GraphicsUnit.Point, ((byte)(0)));
            this.label10.Location = new System.Drawing.Point(7, 26);
            this.label10.Margin = new System.Windows.Forms.Padding(4, 0, 4, 0);
            this.label10.Name = "label10";
            this.label10.Size = new System.Drawing.Size(43, 17);
            this.label10.TabIndex = 32;
            this.label10.Text = "Topic";
            // 
            // txt_MQTT_SubTopic
            // 
            this.txt_MQTT_SubTopic.Location = new System.Drawing.Point(96, 29);
            this.txt_MQTT_SubTopic.Name = "txt_MQTT_SubTopic";
            this.txt_MQTT_SubTopic.Size = new System.Drawing.Size(246, 22);
            this.txt_MQTT_SubTopic.TabIndex = 32;
            // 
            // groupBox3
            // 
            this.groupBox3.Controls.Add(this.label22);
            this.groupBox3.Controls.Add(this.label21);
            this.groupBox3.Controls.Add(this.txt_MQTT_pass);
            this.groupBox3.Controls.Add(this.txt_MQTT_user);
            this.groupBox3.Controls.Add(this.btn_MQTT_genID);
            this.groupBox3.Controls.Add(this.txt_MQTT_KeepAlive);
            this.groupBox3.Controls.Add(this.label17);
            this.groupBox3.Controls.Add(this.label16);
            this.groupBox3.Controls.Add(this.checked_MQTT_cleansession);
            this.groupBox3.Controls.Add(this.label15);
            this.groupBox3.Controls.Add(this.check_MQTT_retained);
            this.groupBox3.Controls.Add(this.txt_MQTT_willmsg);
            this.groupBox3.Controls.Add(this.label14);
            this.groupBox3.Controls.Add(this.txt_MQTT_willTopic);
            this.groupBox3.Controls.Add(this.label13);
            this.groupBox3.Controls.Add(this.label12);
            this.groupBox3.Controls.Add(this.txt_MQTT_deviceID);
            this.groupBox3.Controls.Add(this.label9);
            this.groupBox3.Controls.Add(this.check_MQTT_willFlag);
            this.groupBox3.Location = new System.Drawing.Point(8, 168);
            this.groupBox3.Name = "groupBox3";
            this.groupBox3.Size = new System.Drawing.Size(465, 257);
            this.groupBox3.TabIndex = 22;
            this.groupBox3.TabStop = false;
            this.groupBox3.Text = "Parameter";
            // 
            // label22
            // 
            this.label22.AutoSize = true;
            this.label22.Font = new System.Drawing.Font("Microsoft Sans Serif", 7.8F, System.Drawing.FontStyle.Regular, System.Drawing.GraphicsUnit.Point, ((byte)(0)));
            this.label22.Location = new System.Drawing.Point(218, 52);
            this.label22.Margin = new System.Windows.Forms.Padding(4, 0, 4, 0);
            this.label22.Name = "label22";
            this.label22.Size = new System.Drawing.Size(69, 17);
            this.label22.TabIndex = 35;
            this.label22.Text = "Password";
            // 
            // label21
            // 
            this.label21.AutoSize = true;
            this.label21.Font = new System.Drawing.Font("Microsoft Sans Serif", 7.8F, System.Drawing.FontStyle.Regular, System.Drawing.GraphicsUnit.Point, ((byte)(0)));
            this.label21.Location = new System.Drawing.Point(3, 52);
            this.label21.Margin = new System.Windows.Forms.Padding(4, 0, 4, 0);
            this.label21.Name = "label21";
            this.label21.Size = new System.Drawing.Size(38, 17);
            this.label21.TabIndex = 34;
            this.label21.Text = "User";
            // 
            // txt_MQTT_pass
            // 
            this.txt_MQTT_pass.Location = new System.Drawing.Point(323, 49);
            this.txt_MQTT_pass.Name = "txt_MQTT_pass";
            this.txt_MQTT_pass.Size = new System.Drawing.Size(136, 22);
            this.txt_MQTT_pass.TabIndex = 33;
            // 
            // txt_MQTT_user
            // 
            this.txt_MQTT_user.Location = new System.Drawing.Point(92, 49);
            this.txt_MQTT_user.Name = "txt_MQTT_user";
            this.txt_MQTT_user.Size = new System.Drawing.Size(121, 22);
            this.txt_MQTT_user.TabIndex = 32;
            // 
            // btn_MQTT_genID
            // 
            this.btn_MQTT_genID.Location = new System.Drawing.Point(354, 15);
            this.btn_MQTT_genID.Margin = new System.Windows.Forms.Padding(4);
            this.btn_MQTT_genID.Name = "btn_MQTT_genID";
            this.btn_MQTT_genID.Size = new System.Drawing.Size(104, 28);
            this.btn_MQTT_genID.TabIndex = 11;
            this.btn_MQTT_genID.Text = "Generate";
            this.btn_MQTT_genID.UseVisualStyleBackColor = true;
            this.btn_MQTT_genID.Click += new System.EventHandler(this.btn_MQTT_genID_Click);
            // 
            // txt_MQTT_KeepAlive
            // 
            this.txt_MQTT_KeepAlive.Location = new System.Drawing.Point(92, 79);
            this.txt_MQTT_KeepAlive.Name = "txt_MQTT_KeepAlive";
            this.txt_MQTT_KeepAlive.Size = new System.Drawing.Size(119, 22);
            this.txt_MQTT_KeepAlive.TabIndex = 31;
            this.txt_MQTT_KeepAlive.Text = "60";
            // 
            // label17
            // 
            this.label17.AutoSize = true;
            this.label17.Font = new System.Drawing.Font("Microsoft Sans Serif", 7.8F, System.Drawing.FontStyle.Regular, System.Drawing.GraphicsUnit.Point, ((byte)(0)));
            this.label17.Location = new System.Drawing.Point(4, 80);
            this.label17.Margin = new System.Windows.Forms.Padding(4, 0, 4, 0);
            this.label17.Name = "label17";
            this.label17.Size = new System.Drawing.Size(75, 17);
            this.label17.TabIndex = 30;
            this.label17.Text = "Keep Alive";
            // 
            // label16
            // 
            this.label16.AutoSize = true;
            this.label16.Font = new System.Drawing.Font("Microsoft Sans Serif", 7.8F, System.Drawing.FontStyle.Regular, System.Drawing.GraphicsUnit.Point, ((byte)(0)));
            this.label16.Location = new System.Drawing.Point(217, 80);
            this.label16.Margin = new System.Windows.Forms.Padding(4, 0, 4, 0);
            this.label16.Name = "label16";
            this.label16.Size = new System.Drawing.Size(98, 17);
            this.label16.TabIndex = 29;
            this.label16.Text = "Clean Session";
            // 
            // checked_MQTT_cleansession
            // 
            this.checked_MQTT_cleansession.AutoSize = true;
            this.checked_MQTT_cleansession.CheckAlign = System.Drawing.ContentAlignment.MiddleRight;
            this.checked_MQTT_cleansession.Checked = true;
            this.checked_MQTT_cleansession.CheckState = System.Windows.Forms.CheckState.Checked;
            this.checked_MQTT_cleansession.Location = new System.Drawing.Point(322, 80);
            this.checked_MQTT_cleansession.Name = "checked_MQTT_cleansession";
            this.checked_MQTT_cleansession.Size = new System.Drawing.Size(18, 17);
            this.checked_MQTT_cleansession.TabIndex = 28;
            this.checked_MQTT_cleansession.UseVisualStyleBackColor = true;
            // 
            // label15
            // 
            this.label15.AutoSize = true;
            this.label15.Font = new System.Drawing.Font("Microsoft Sans Serif", 7.8F, System.Drawing.FontStyle.Regular, System.Drawing.GraphicsUnit.Point, ((byte)(0)));
            this.label15.Location = new System.Drawing.Point(218, 107);
            this.label15.Margin = new System.Windows.Forms.Padding(4, 0, 4, 0);
            this.label15.Name = "label15";
            this.label15.Size = new System.Drawing.Size(91, 17);
            this.label15.TabIndex = 27;
            this.label15.Text = "Will Retained";
            // 
            // check_MQTT_retained
            // 
            this.check_MQTT_retained.AutoSize = true;
            this.check_MQTT_retained.CheckAlign = System.Drawing.ContentAlignment.MiddleRight;
            this.check_MQTT_retained.Location = new System.Drawing.Point(322, 107);
            this.check_MQTT_retained.Name = "check_MQTT_retained";
            this.check_MQTT_retained.Size = new System.Drawing.Size(18, 17);
            this.check_MQTT_retained.TabIndex = 26;
            this.check_MQTT_retained.UseVisualStyleBackColor = true;
            // 
            // txt_MQTT_willmsg
            // 
            this.txt_MQTT_willmsg.Location = new System.Drawing.Point(92, 155);
            this.txt_MQTT_willmsg.Name = "txt_MQTT_willmsg";
            this.txt_MQTT_willmsg.Size = new System.Drawing.Size(367, 83);
            this.txt_MQTT_willmsg.TabIndex = 25;
            this.txt_MQTT_willmsg.Text = "";
            // 
            // label14
            // 
            this.label14.AutoSize = true;
            this.label14.Font = new System.Drawing.Font("Microsoft Sans Serif", 7.8F, System.Drawing.FontStyle.Regular, System.Drawing.GraphicsUnit.Point, ((byte)(0)));
            this.label14.Location = new System.Drawing.Point(3, 155);
            this.label14.Margin = new System.Windows.Forms.Padding(4, 0, 4, 0);
            this.label14.Name = "label14";
            this.label14.Size = new System.Drawing.Size(91, 17);
            this.label14.TabIndex = 24;
            this.label14.Text = "Will Message";
            // 
            // txt_MQTT_willTopic
            // 
            this.txt_MQTT_willTopic.Location = new System.Drawing.Point(92, 127);
            this.txt_MQTT_willTopic.Name = "txt_MQTT_willTopic";
            this.txt_MQTT_willTopic.Size = new System.Drawing.Size(366, 22);
            this.txt_MQTT_willTopic.TabIndex = 23;
            // 
            // label13
            // 
            this.label13.AutoSize = true;
            this.label13.Font = new System.Drawing.Font("Microsoft Sans Serif", 7.8F, System.Drawing.FontStyle.Regular, System.Drawing.GraphicsUnit.Point, ((byte)(0)));
            this.label13.Location = new System.Drawing.Point(4, 132);
            this.label13.Margin = new System.Windows.Forms.Padding(4, 0, 4, 0);
            this.label13.Name = "label13";
            this.label13.Size = new System.Drawing.Size(69, 17);
            this.label13.TabIndex = 22;
            this.label13.Text = "Will Topic";
            // 
            // label12
            // 
            this.label12.AutoSize = true;
            this.label12.Font = new System.Drawing.Font("Microsoft Sans Serif", 7.8F, System.Drawing.FontStyle.Regular, System.Drawing.GraphicsUnit.Point, ((byte)(0)));
            this.label12.Location = new System.Drawing.Point(4, 106);
            this.label12.Margin = new System.Windows.Forms.Padding(4, 0, 4, 0);
            this.label12.Name = "label12";
            this.label12.Size = new System.Drawing.Size(61, 17);
            this.label12.TabIndex = 21;
            this.label12.Text = "Will Flag";
            // 
            // txt_MQTT_deviceID
            // 
            this.txt_MQTT_deviceID.Location = new System.Drawing.Point(92, 18);
            this.txt_MQTT_deviceID.Name = "txt_MQTT_deviceID";
            this.txt_MQTT_deviceID.Size = new System.Drawing.Size(223, 22);
            this.txt_MQTT_deviceID.TabIndex = 19;
            // 
            // label9
            // 
            this.label9.AutoSize = true;
            this.label9.Font = new System.Drawing.Font("Microsoft Sans Serif", 7.8F, System.Drawing.FontStyle.Regular, System.Drawing.GraphicsUnit.Point, ((byte)(0)));
            this.label9.Location = new System.Drawing.Point(3, 21);
            this.label9.Margin = new System.Windows.Forms.Padding(4, 0, 4, 0);
            this.label9.Name = "label9";
            this.label9.Size = new System.Drawing.Size(68, 17);
            this.label9.TabIndex = 18;
            this.label9.Text = "Device ID";
            // 
            // check_MQTT_willFlag
            // 
            this.check_MQTT_willFlag.AutoSize = true;
            this.check_MQTT_willFlag.CheckAlign = System.Drawing.ContentAlignment.MiddleRight;
            this.check_MQTT_willFlag.Location = new System.Drawing.Point(92, 107);
            this.check_MQTT_willFlag.Name = "check_MQTT_willFlag";
            this.check_MQTT_willFlag.Size = new System.Drawing.Size(18, 17);
            this.check_MQTT_willFlag.TabIndex = 20;
            this.check_MQTT_willFlag.UseVisualStyleBackColor = true;
            // 
            // groupBox2
            // 
            this.groupBox2.Controls.Add(this.btn_MQTTStop);
            this.groupBox2.Controls.Add(this.check_mqtt_KeyFile);
            this.groupBox2.Controls.Add(this.check_mqtt_CertFile);
            this.groupBox2.Controls.Add(this.check_mqtt_CAFile);
            this.groupBox2.Controls.Add(this.txt_mqtt_KeyFile);
            this.groupBox2.Controls.Add(this.txt_mqtt_CertFile);
            this.groupBox2.Controls.Add(this.label25);
            this.groupBox2.Controls.Add(this.label24);
            this.groupBox2.Controls.Add(this.label23);
            this.groupBox2.Controls.Add(this.txt_mqtt_CAFile);
            this.groupBox2.Controls.Add(this.btn_MQTTConnect);
            this.groupBox2.Controls.Add(this.cb_MQTTMode);
            this.groupBox2.Controls.Add(this.label7);
            this.groupBox2.Controls.Add(this.txt_MQTT_broker);
            this.groupBox2.Controls.Add(this.label8);
            this.groupBox2.Controls.Add(this.txt_MQTT_Port);
            this.groupBox2.Location = new System.Drawing.Point(8, 3);
            this.groupBox2.Name = "groupBox2";
            this.groupBox2.Size = new System.Drawing.Size(465, 160);
            this.groupBox2.TabIndex = 21;
            this.groupBox2.TabStop = false;
            this.groupBox2.Text = "Server";
            // 
            // btn_MQTTStop
            // 
            this.btn_MQTTStop.Location = new System.Drawing.Point(354, 122);
            this.btn_MQTTStop.Margin = new System.Windows.Forms.Padding(4);
            this.btn_MQTTStop.Name = "btn_MQTTStop";
            this.btn_MQTTStop.Size = new System.Drawing.Size(104, 28);
            this.btn_MQTTStop.TabIndex = 41;
            this.btn_MQTTStop.Text = "Stop";
            this.btn_MQTTStop.UseVisualStyleBackColor = true;
            this.btn_MQTTStop.Click += new System.EventHandler(this.btn_MQTTStop_Click);
            // 
            // check_mqtt_KeyFile
            // 
            this.check_mqtt_KeyFile.AutoSize = true;
            this.check_mqtt_KeyFile.CheckAlign = System.Drawing.ContentAlignment.MiddleRight;
            this.check_mqtt_KeyFile.Location = new System.Drawing.Point(323, 138);
            this.check_mqtt_KeyFile.Name = "check_mqtt_KeyFile";
            this.check_mqtt_KeyFile.Size = new System.Drawing.Size(18, 17);
            this.check_mqtt_KeyFile.TabIndex = 40;
            this.check_mqtt_KeyFile.UseVisualStyleBackColor = true;
            this.check_mqtt_KeyFile.CheckedChanged += new System.EventHandler(this.check_mqtt_KeyFile_CheckedChanged);
            // 
            // check_mqtt_CertFile
            // 
            this.check_mqtt_CertFile.AutoSize = true;
            this.check_mqtt_CertFile.CheckAlign = System.Drawing.ContentAlignment.MiddleRight;
            this.check_mqtt_CertFile.Location = new System.Drawing.Point(323, 110);
            this.check_mqtt_CertFile.Name = "check_mqtt_CertFile";
            this.check_mqtt_CertFile.Size = new System.Drawing.Size(18, 17);
            this.check_mqtt_CertFile.TabIndex = 39;
            this.check_mqtt_CertFile.UseVisualStyleBackColor = true;
            this.check_mqtt_CertFile.CheckedChanged += new System.EventHandler(this.check_mqtt_CertFile_CheckedChanged);
            // 
            // check_mqtt_CAFile
            // 
            this.check_mqtt_CAFile.AutoSize = true;
            this.check_mqtt_CAFile.CheckAlign = System.Drawing.ContentAlignment.MiddleRight;
            this.check_mqtt_CAFile.Checked = true;
            this.check_mqtt_CAFile.CheckState = System.Windows.Forms.CheckState.Checked;
            this.check_mqtt_CAFile.Location = new System.Drawing.Point(323, 82);
            this.check_mqtt_CAFile.Name = "check_mqtt_CAFile";
            this.check_mqtt_CAFile.Size = new System.Drawing.Size(18, 17);
            this.check_mqtt_CAFile.TabIndex = 36;
            this.check_mqtt_CAFile.UseVisualStyleBackColor = true;
            this.check_mqtt_CAFile.CheckedChanged += new System.EventHandler(this.check_mqtt_CAFile_CheckedChanged);
            // 
            // txt_mqtt_KeyFile
            // 
            this.txt_mqtt_KeyFile.Location = new System.Drawing.Point(91, 133);
            this.txt_mqtt_KeyFile.Name = "txt_mqtt_KeyFile";
            this.txt_mqtt_KeyFile.Size = new System.Drawing.Size(223, 22);
            this.txt_mqtt_KeyFile.TabIndex = 38;
            // 
            // txt_mqtt_CertFile
            // 
            this.txt_mqtt_CertFile.Location = new System.Drawing.Point(92, 105);
            this.txt_mqtt_CertFile.Name = "txt_mqtt_CertFile";
            this.txt_mqtt_CertFile.Size = new System.Drawing.Size(223, 22);
            this.txt_mqtt_CertFile.TabIndex = 37;
            // 
            // label25
            // 
            this.label25.AutoSize = true;
            this.label25.Font = new System.Drawing.Font("Microsoft Sans Serif", 7.8F, System.Drawing.FontStyle.Regular, System.Drawing.GraphicsUnit.Point, ((byte)(0)));
            this.label25.Location = new System.Drawing.Point(6, 133);
            this.label25.Margin = new System.Windows.Forms.Padding(4, 0, 4, 0);
            this.label25.Name = "label25";
            this.label25.Size = new System.Drawing.Size(71, 17);
            this.label25.TabIndex = 36;
            this.label25.Text = "Client Key";
            // 
            // label24
            // 
            this.label24.AutoSize = true;
            this.label24.Font = new System.Drawing.Font("Microsoft Sans Serif", 7.8F, System.Drawing.FontStyle.Regular, System.Drawing.GraphicsUnit.Point, ((byte)(0)));
            this.label24.Location = new System.Drawing.Point(6, 108);
            this.label24.Margin = new System.Windows.Forms.Padding(4, 0, 4, 0);
            this.label24.Name = "label24";
            this.label24.Size = new System.Drawing.Size(73, 17);
            this.label24.TabIndex = 35;
            this.label24.Text = "Client Cert";
            // 
            // label23
            // 
            this.label23.AutoSize = true;
            this.label23.Font = new System.Drawing.Font("Microsoft Sans Serif", 7.8F, System.Drawing.FontStyle.Regular, System.Drawing.GraphicsUnit.Point, ((byte)(0)));
            this.label23.Location = new System.Drawing.Point(7, 80);
            this.label23.Margin = new System.Windows.Forms.Padding(4, 0, 4, 0);
            this.label23.Name = "label23";
            this.label23.Size = new System.Drawing.Size(60, 17);
            this.label23.TabIndex = 34;
            this.label23.Text = "CA Root";
            // 
            // txt_mqtt_CAFile
            // 
            this.txt_mqtt_CAFile.Location = new System.Drawing.Point(91, 77);
            this.txt_mqtt_CAFile.Name = "txt_mqtt_CAFile";
            this.txt_mqtt_CAFile.Size = new System.Drawing.Size(223, 22);
            this.txt_mqtt_CAFile.TabIndex = 33;
            this.txt_mqtt_CAFile.Text = ".\\cert\\mosquitto.org.crt";
            // 
            // btn_MQTTConnect
            // 
            this.btn_MQTTConnect.Location = new System.Drawing.Point(354, 86);
            this.btn_MQTTConnect.Margin = new System.Windows.Forms.Padding(4);
            this.btn_MQTTConnect.Name = "btn_MQTTConnect";
            this.btn_MQTTConnect.Size = new System.Drawing.Size(104, 28);
            this.btn_MQTTConnect.TabIndex = 32;
            this.btn_MQTTConnect.Text = "Connect";
            this.btn_MQTTConnect.UseVisualStyleBackColor = true;
            this.btn_MQTTConnect.Click += new System.EventHandler(this.btn_MQTTConnect_Click);
            // 
            // cb_MQTTMode
            // 
            this.cb_MQTTMode.FormattingEnabled = true;
            this.cb_MQTTMode.Items.AddRange(new object[] {
            "MQTT",
            "TCP-MQTT (Bugs)",
            "MQTTS"});
            this.cb_MQTTMode.Location = new System.Drawing.Point(354, 53);
            this.cb_MQTTMode.Margin = new System.Windows.Forms.Padding(4);
            this.cb_MQTTMode.Name = "cb_MQTTMode";
            this.cb_MQTTMode.Size = new System.Drawing.Size(104, 24);
            this.cb_MQTTMode.TabIndex = 2;
            this.cb_MQTTMode.Text = "MQTT";
            this.cb_MQTTMode.SelectedIndexChanged += new System.EventHandler(this.cb_MQTTMode_SelectedIndexChanged);
            // 
            // label7
            // 
            this.label7.AutoSize = true;
            this.label7.Font = new System.Drawing.Font("Microsoft Sans Serif", 7.8F, System.Drawing.FontStyle.Regular, System.Drawing.GraphicsUnit.Point, ((byte)(0)));
            this.label7.Location = new System.Drawing.Point(9, 26);
            this.label7.Margin = new System.Windows.Forms.Padding(4, 0, 4, 0);
            this.label7.Name = "label7";
            this.label7.Size = new System.Drawing.Size(72, 17);
            this.label7.TabIndex = 15;
            this.label7.Text = "IP/Domain";
            // 
            // txt_MQTT_broker
            // 
            this.txt_MQTT_broker.Location = new System.Drawing.Point(92, 21);
            this.txt_MQTT_broker.Name = "txt_MQTT_broker";
            this.txt_MQTT_broker.Size = new System.Drawing.Size(366, 22);
            this.txt_MQTT_broker.TabIndex = 14;
            this.txt_MQTT_broker.Text = "test.mosquitto.org";
            // 
            // label8
            // 
            this.label8.AutoSize = true;
            this.label8.Font = new System.Drawing.Font("Microsoft Sans Serif", 7.8F, System.Drawing.FontStyle.Regular, System.Drawing.GraphicsUnit.Point, ((byte)(0)));
            this.label8.Location = new System.Drawing.Point(9, 53);
            this.label8.Margin = new System.Windows.Forms.Padding(4, 0, 4, 0);
            this.label8.Name = "label8";
            this.label8.Size = new System.Drawing.Size(34, 17);
            this.label8.TabIndex = 16;
            this.label8.Text = "Port";
            // 
            // txt_MQTT_Port
            // 
            this.txt_MQTT_Port.Location = new System.Drawing.Point(92, 49);
            this.txt_MQTT_Port.Name = "txt_MQTT_Port";
            this.txt_MQTT_Port.Size = new System.Drawing.Size(87, 22);
            this.txt_MQTT_Port.TabIndex = 17;
            this.txt_MQTT_Port.Text = "1883";
            // 
            // tab_SMSCall
            // 
            this.tab_SMSCall.Controls.Add(this.groupBox7);
            this.tab_SMSCall.Controls.Add(this.groupBox6);
            this.tab_SMSCall.Location = new System.Drawing.Point(4, 25);
            this.tab_SMSCall.Name = "tab_SMSCall";
            this.tab_SMSCall.Size = new System.Drawing.Size(484, 657);
            this.tab_SMSCall.TabIndex = 2;
            this.tab_SMSCall.Text = "SMS-Call";
            this.tab_SMSCall.UseVisualStyleBackColor = true;
            // 
            // groupBox7
            // 
            this.groupBox7.Controls.Add(this.label4);
            this.groupBox7.Controls.Add(this.txt_SMS_Phone);
            this.groupBox7.Controls.Add(this.btn_SMS);
            this.groupBox7.Controls.Add(this.label5);
            this.groupBox7.Controls.Add(this.txt_SMS_Msg);
            this.groupBox7.Location = new System.Drawing.Point(9, 12);
            this.groupBox7.Name = "groupBox7";
            this.groupBox7.Size = new System.Drawing.Size(464, 265);
            this.groupBox7.TabIndex = 23;
            this.groupBox7.TabStop = false;
            this.groupBox7.Text = "SMS";
            // 
            // label4
            // 
            this.label4.AutoSize = true;
            this.label4.Font = new System.Drawing.Font("Microsoft Sans Serif", 7.8F, System.Drawing.FontStyle.Regular, System.Drawing.GraphicsUnit.Point, ((byte)(0)));
            this.label4.Location = new System.Drawing.Point(7, 31);
            this.label4.Margin = new System.Windows.Forms.Padding(4, 0, 4, 0);
            this.label4.Name = "label4";
            this.label4.Size = new System.Drawing.Size(103, 17);
            this.label4.TabIndex = 11;
            this.label4.Text = "Phone Number";
            // 
            // txt_SMS_Phone
            // 
            this.txt_SMS_Phone.Location = new System.Drawing.Point(160, 28);
            this.txt_SMS_Phone.Name = "txt_SMS_Phone";
            this.txt_SMS_Phone.Size = new System.Drawing.Size(210, 22);
            this.txt_SMS_Phone.TabIndex = 0;
            // 
            // btn_SMS
            // 
            this.btn_SMS.Location = new System.Drawing.Point(383, 25);
            this.btn_SMS.Margin = new System.Windows.Forms.Padding(4);
            this.btn_SMS.Name = "btn_SMS";
            this.btn_SMS.Size = new System.Drawing.Size(75, 28);
            this.btn_SMS.TabIndex = 11;
            this.btn_SMS.Text = "Send";
            this.btn_SMS.UseVisualStyleBackColor = true;
            this.btn_SMS.Click += new System.EventHandler(this.btn_SMS_Click);
            // 
            // label5
            // 
            this.label5.AutoSize = true;
            this.label5.Font = new System.Drawing.Font("Microsoft Sans Serif", 7.8F, System.Drawing.FontStyle.Regular, System.Drawing.GraphicsUnit.Point, ((byte)(0)));
            this.label5.Location = new System.Drawing.Point(7, 63);
            this.label5.Margin = new System.Windows.Forms.Padding(4, 0, 4, 0);
            this.label5.Name = "label5";
            this.label5.Size = new System.Drawing.Size(65, 17);
            this.label5.TabIndex = 12;
            this.label5.Text = "Message";
            // 
            // txt_SMS_Msg
            // 
            this.txt_SMS_Msg.Location = new System.Drawing.Point(10, 83);
            this.txt_SMS_Msg.Name = "txt_SMS_Msg";
            this.txt_SMS_Msg.Size = new System.Drawing.Size(451, 176);
            this.txt_SMS_Msg.TabIndex = 13;
            this.txt_SMS_Msg.Text = "";
            // 
            // groupBox6
            // 
            this.groupBox6.Controls.Add(this.txt_callPhone);
            this.groupBox6.Controls.Add(this.label6);
            this.groupBox6.Controls.Add(this.btnAnswer);
            this.groupBox6.Controls.Add(this.btn_Call);
            this.groupBox6.Controls.Add(this.btn_CallHangUp);
            this.groupBox6.Location = new System.Drawing.Point(3, 287);
            this.groupBox6.Name = "groupBox6";
            this.groupBox6.Size = new System.Drawing.Size(470, 134);
            this.groupBox6.TabIndex = 22;
            this.groupBox6.TabStop = false;
            this.groupBox6.Text = "Call";
            // 
            // txt_callPhone
            // 
            this.txt_callPhone.Location = new System.Drawing.Point(166, 27);
            this.txt_callPhone.Name = "txt_callPhone";
            this.txt_callPhone.Size = new System.Drawing.Size(210, 22);
            this.txt_callPhone.TabIndex = 17;
            // 
            // label6
            // 
            this.label6.AutoSize = true;
            this.label6.Font = new System.Drawing.Font("Microsoft Sans Serif", 7.8F, System.Drawing.FontStyle.Regular, System.Drawing.GraphicsUnit.Point, ((byte)(0)));
            this.label6.Location = new System.Drawing.Point(13, 27);
            this.label6.Margin = new System.Windows.Forms.Padding(4, 0, 4, 0);
            this.label6.Name = "label6";
            this.label6.Size = new System.Drawing.Size(103, 17);
            this.label6.TabIndex = 18;
            this.label6.Text = "Phone Number";
            // 
            // btnAnswer
            // 
            this.btnAnswer.Location = new System.Drawing.Point(389, 92);
            this.btnAnswer.Margin = new System.Windows.Forms.Padding(4);
            this.btnAnswer.Name = "btnAnswer";
            this.btnAnswer.Size = new System.Drawing.Size(74, 28);
            this.btnAnswer.TabIndex = 21;
            this.btnAnswer.Text = "Answer";
            this.btnAnswer.UseVisualStyleBackColor = true;
            this.btnAnswer.Click += new System.EventHandler(this.btnAnswer_Click);
            // 
            // btn_Call
            // 
            this.btn_Call.Location = new System.Drawing.Point(389, 22);
            this.btn_Call.Margin = new System.Windows.Forms.Padding(4);
            this.btn_Call.Name = "btn_Call";
            this.btn_Call.Size = new System.Drawing.Size(74, 28);
            this.btn_Call.TabIndex = 19;
            this.btn_Call.Text = "Call";
            this.btn_Call.UseVisualStyleBackColor = true;
            this.btn_Call.Click += new System.EventHandler(this.btn_Call_Click);
            // 
            // btn_CallHangUp
            // 
            this.btn_CallHangUp.Location = new System.Drawing.Point(389, 56);
            this.btn_CallHangUp.Margin = new System.Windows.Forms.Padding(4);
            this.btn_CallHangUp.Name = "btn_CallHangUp";
            this.btn_CallHangUp.Size = new System.Drawing.Size(74, 28);
            this.btn_CallHangUp.TabIndex = 20;
            this.btn_CallHangUp.Text = "Hang Up";
            this.btn_CallHangUp.UseVisualStyleBackColor = true;
            this.btn_CallHangUp.Click += new System.EventHandler(this.btn_CallHangUp_Click);
            // 
            // tab_cmd
            // 
            this.tab_cmd.Controls.Add(this.lb_ATCmdDesc_Detail);
            this.tab_cmd.Controls.Add(this.lb_ATCmdDesc);
            this.tab_cmd.Controls.Add(this.btn_Send);
            this.tab_cmd.Controls.Add(this.userCmd_Group);
            this.tab_cmd.Controls.Add(this.txt_ATCommand);
            this.tab_cmd.Controls.Add(this.cb_ATCommand);
            this.tab_cmd.Controls.Add(this.label3);
            this.tab_cmd.Location = new System.Drawing.Point(4, 25);
            this.tab_cmd.Name = "tab_cmd";
            this.tab_cmd.Padding = new System.Windows.Forms.Padding(3);
            this.tab_cmd.Size = new System.Drawing.Size(484, 657);
            this.tab_cmd.TabIndex = 1;
            this.tab_cmd.Text = "Command";
            this.tab_cmd.UseVisualStyleBackColor = true;
            // 
            // lb_ATCmdDesc_Detail
            // 
            this.lb_ATCmdDesc_Detail.BackColor = System.Drawing.Color.Silver;
            this.lb_ATCmdDesc_Detail.Font = new System.Drawing.Font("Microsoft Sans Serif", 7.8F, System.Drawing.FontStyle.Regular, System.Drawing.GraphicsUnit.Point, ((byte)(0)));
            this.lb_ATCmdDesc_Detail.Location = new System.Drawing.Point(9, 108);
            this.lb_ATCmdDesc_Detail.Margin = new System.Windows.Forms.Padding(4, 0, 4, 0);
            this.lb_ATCmdDesc_Detail.Name = "lb_ATCmdDesc_Detail";
            this.lb_ATCmdDesc_Detail.Size = new System.Drawing.Size(464, 97);
            this.lb_ATCmdDesc_Detail.TabIndex = 13;
            // 
            // lb_ATCmdDesc
            // 
            this.lb_ATCmdDesc.Font = new System.Drawing.Font("Microsoft Sans Serif", 7.8F, System.Drawing.FontStyle.Bold, System.Drawing.GraphicsUnit.Point, ((byte)(0)));
            this.lb_ATCmdDesc.Location = new System.Drawing.Point(10, 80);
            this.lb_ATCmdDesc.Margin = new System.Windows.Forms.Padding(4, 0, 4, 0);
            this.lb_ATCmdDesc.Name = "lb_ATCmdDesc";
            this.lb_ATCmdDesc.Size = new System.Drawing.Size(466, 28);
            this.lb_ATCmdDesc.TabIndex = 11;
            this.lb_ATCmdDesc.Text = "None";
            // 
            // btn_Send
            // 
            this.btn_Send.Location = new System.Drawing.Point(372, 48);
            this.btn_Send.Margin = new System.Windows.Forms.Padding(4);
            this.btn_Send.Name = "btn_Send";
            this.btn_Send.Size = new System.Drawing.Size(101, 28);
            this.btn_Send.TabIndex = 11;
            this.btn_Send.Text = "Send";
            this.btn_Send.UseVisualStyleBackColor = true;
            this.btn_Send.Click += new System.EventHandler(this.btn_Send_Click);
            // 
            // userCmd_Group
            // 
            this.userCmd_Group.Location = new System.Drawing.Point(3, 208);
            this.userCmd_Group.Name = "userCmd_Group";
            this.userCmd_Group.Size = new System.Drawing.Size(473, 443);
            this.userCmd_Group.TabIndex = 14;
            this.userCmd_Group.TabStop = false;
            this.userCmd_Group.Text = "User Command";
            // 
            // txt_ATCommand
            // 
            this.txt_ATCommand.Font = new System.Drawing.Font("Microsoft Sans Serif", 7.8F, System.Drawing.FontStyle.Regular, System.Drawing.GraphicsUnit.Point, ((byte)(0)));
            this.txt_ATCommand.Location = new System.Drawing.Point(10, 51);
            this.txt_ATCommand.Name = "txt_ATCommand";
            this.txt_ATCommand.Size = new System.Drawing.Size(349, 22);
            this.txt_ATCommand.TabIndex = 12;
            // 
            // cb_ATCommand
            // 
            this.cb_ATCommand.Font = new System.Drawing.Font("Microsoft Sans Serif", 7.8F, System.Drawing.FontStyle.Bold, System.Drawing.GraphicsUnit.Point, ((byte)(0)));
            this.cb_ATCommand.FormattingEnabled = true;
            this.cb_ATCommand.Location = new System.Drawing.Point(149, 20);
            this.cb_ATCommand.Margin = new System.Windows.Forms.Padding(4);
            this.cb_ATCommand.Name = "cb_ATCommand";
            this.cb_ATCommand.Size = new System.Drawing.Size(210, 24);
            this.cb_ATCommand.TabIndex = 11;
            this.cb_ATCommand.SelectedIndexChanged += new System.EventHandler(this.cb_ATCommand_SelectedIndexChanged);
            // 
            // label3
            // 
            this.label3.AutoSize = true;
            this.label3.Font = new System.Drawing.Font("Microsoft Sans Serif", 7.8F, System.Drawing.FontStyle.Regular, System.Drawing.GraphicsUnit.Point, ((byte)(0)));
            this.label3.Location = new System.Drawing.Point(5, 23);
            this.label3.Margin = new System.Windows.Forms.Padding(4, 0, 4, 0);
            this.label3.Name = "label3";
            this.label3.Size = new System.Drawing.Size(136, 17);
            this.label3.TabIndex = 11;
            this.label3.Text = "Select AT Command";
            // 
            // tab_Info
            // 
            this.tab_Info.Controls.Add(this.groupBox12);
            this.tab_Info.Controls.Add(this.groupBox11);
            this.tab_Info.Controls.Add(this.groupBox10);
            this.tab_Info.Controls.Add(this.btn_reload);
            this.tab_Info.Controls.Add(this.btn_usbesim);
            this.tab_Info.Controls.Add(this.btn_simimei);
            this.tab_Info.Controls.Add(this.btn_FunctionOff);
            this.tab_Info.Controls.Add(this.btn_FuncOn);
            this.tab_Info.Controls.Add(this.btn_FuncCheck);
            this.tab_Info.Controls.Add(this.btn_ReadBatt);
            this.tab_Info.Controls.Add(this.btn_callAns);
            this.tab_Info.Controls.Add(this.btn_callHang);
            this.tab_Info.Controls.Add(this.btn_DisEcho);
            this.tab_Info.Controls.Add(this.btn_enEcho);
            this.tab_Info.Controls.Add(this.btn_ReadIMEI);
            this.tab_Info.Controls.Add(this.btn_CSQ);
            this.tab_Info.Controls.Add(this.btn_checkPin);
            this.tab_Info.Controls.Add(this.btn_ReadDeviceModel);
            this.tab_Info.Controls.Add(this.btn_ReadInfo);
            this.tab_Info.Location = new System.Drawing.Point(4, 25);
            this.tab_Info.Name = "tab_Info";
            this.tab_Info.Padding = new System.Windows.Forms.Padding(3);
            this.tab_Info.Size = new System.Drawing.Size(484, 657);
            this.tab_Info.TabIndex = 0;
            this.tab_Info.Text = "Info";
            this.tab_Info.UseVisualStyleBackColor = true;
            // 
            // groupBox12
            // 
            this.groupBox12.Controls.Add(this.lynq_gps_off);
            this.groupBox12.Controls.Add(this.button6);
            this.groupBox12.Controls.Add(this.lynq_lbs);
            this.groupBox12.Controls.Add(this.lynq_gps_on);
            this.groupBox12.Controls.Add(this.lynq_start_gps);
            this.groupBox12.Controls.Add(this.lynq_rst);
            this.groupBox12.Location = new System.Drawing.Point(307, 348);
            this.groupBox12.Name = "groupBox12";
            this.groupBox12.Size = new System.Drawing.Size(159, 304);
            this.groupBox12.TabIndex = 26;
            this.groupBox12.TabStop = false;
            this.groupBox12.Text = "LYNQ";
            // 
            // button6
            // 
            this.button6.Location = new System.Drawing.Point(6, 225);
            this.button6.Name = "button6";
            this.button6.Size = new System.Drawing.Size(147, 35);
            this.button6.TabIndex = 23;
            this.button6.Text = "Enable LBS";
            this.button6.UseVisualStyleBackColor = true;
            this.button6.Click += new System.EventHandler(this.lynq_lbs_enable_Click);
            // 
            // lynq_lbs
            // 
            this.lynq_lbs.Location = new System.Drawing.Point(6, 263);
            this.lynq_lbs.Name = "lynq_lbs";
            this.lynq_lbs.Size = new System.Drawing.Size(147, 35);
            this.lynq_lbs.TabIndex = 22;
            this.lynq_lbs.Text = "Read LBS";
            this.lynq_lbs.UseVisualStyleBackColor = true;
            this.lynq_lbs.Click += new System.EventHandler(this.lynq_lbs_Click);
            // 
            // lynq_gps_on
            // 
            this.lynq_gps_on.Location = new System.Drawing.Point(6, 62);
            this.lynq_gps_on.Name = "lynq_gps_on";
            this.lynq_gps_on.Size = new System.Drawing.Size(147, 35);
            this.lynq_gps_on.TabIndex = 16;
            this.lynq_gps_on.Text = "Turn On GPS";
            this.lynq_gps_on.UseVisualStyleBackColor = true;
            this.lynq_gps_on.Click += new System.EventHandler(this.lynq_gps_on_Click);
            // 
            // lynq_start_gps
            // 
            this.lynq_start_gps.Location = new System.Drawing.Point(6, 143);
            this.lynq_start_gps.Name = "lynq_start_gps";
            this.lynq_start_gps.Size = new System.Drawing.Size(147, 35);
            this.lynq_start_gps.TabIndex = 17;
            this.lynq_start_gps.Text = "Start GPS";
            this.lynq_start_gps.UseVisualStyleBackColor = true;
            this.lynq_start_gps.Click += new System.EventHandler(this.lynq_gps_start_Click);
            // 
            // lynq_rst
            // 
            this.lynq_rst.BackColor = System.Drawing.Color.Tomato;
            this.lynq_rst.Location = new System.Drawing.Point(6, 21);
            this.lynq_rst.Name = "lynq_rst";
            this.lynq_rst.Size = new System.Drawing.Size(147, 35);
            this.lynq_rst.TabIndex = 7;
            this.lynq_rst.Text = "Reset";
            this.lynq_rst.UseVisualStyleBackColor = false;
            this.lynq_rst.Click += new System.EventHandler(this.lynq_rst_Click);
            // 
            // groupBox11
            // 
            this.groupBox11.Controls.Add(this.qt_gps_on);
            this.groupBox11.Controls.Add(this.qt_enable_agps);
            this.groupBox11.Controls.Add(this.qt_gps_rmc);
            this.groupBox11.Controls.Add(this.qt_gps_loc);
            this.groupBox11.Controls.Add(this.quectel_btn_rst);
            this.groupBox11.Location = new System.Drawing.Point(148, 347);
            this.groupBox11.Name = "groupBox11";
            this.groupBox11.Size = new System.Drawing.Size(159, 304);
            this.groupBox11.TabIndex = 25;
            this.groupBox11.TabStop = false;
            this.groupBox11.Text = "Quectel";
            // 
            // qt_gps_on
            // 
            this.qt_gps_on.Location = new System.Drawing.Point(6, 62);
            this.qt_gps_on.Name = "qt_gps_on";
            this.qt_gps_on.Size = new System.Drawing.Size(147, 35);
            this.qt_gps_on.TabIndex = 16;
            this.qt_gps_on.Text = "Turn On GPS";
            this.qt_gps_on.UseVisualStyleBackColor = true;
            this.qt_gps_on.Click += new System.EventHandler(this.qt_gps_on_Click);
            // 
            // qt_enable_agps
            // 
            this.qt_enable_agps.Location = new System.Drawing.Point(6, 103);
            this.qt_enable_agps.Name = "qt_enable_agps";
            this.qt_enable_agps.Size = new System.Drawing.Size(147, 35);
            this.qt_enable_agps.TabIndex = 17;
            this.qt_enable_agps.Text = "Enable AGPS";
            this.qt_enable_agps.UseVisualStyleBackColor = true;
            this.qt_enable_agps.Click += new System.EventHandler(this.qt_enable_agps_Click);
            // 
            // qt_gps_rmc
            // 
            this.qt_gps_rmc.Location = new System.Drawing.Point(6, 144);
            this.qt_gps_rmc.Name = "qt_gps_rmc";
            this.qt_gps_rmc.Size = new System.Drawing.Size(147, 35);
            this.qt_gps_rmc.TabIndex = 18;
            this.qt_gps_rmc.Text = "GPS NMEA RMC";
            this.qt_gps_rmc.UseVisualStyleBackColor = true;
            this.qt_gps_rmc.Click += new System.EventHandler(this.button6_Click);
            // 
            // qt_gps_loc
            // 
            this.qt_gps_loc.Location = new System.Drawing.Point(6, 185);
            this.qt_gps_loc.Name = "qt_gps_loc";
            this.qt_gps_loc.Size = new System.Drawing.Size(147, 35);
            this.qt_gps_loc.TabIndex = 19;
            this.qt_gps_loc.Text = "GPS Location";
            this.qt_gps_loc.UseVisualStyleBackColor = true;
            this.qt_gps_loc.Click += new System.EventHandler(this.qt_gps_loc_Click);
            // 
            // quectel_btn_rst
            // 
            this.quectel_btn_rst.BackColor = System.Drawing.Color.Tomato;
            this.quectel_btn_rst.Location = new System.Drawing.Point(6, 21);
            this.quectel_btn_rst.Name = "quectel_btn_rst";
            this.quectel_btn_rst.Size = new System.Drawing.Size(147, 35);
            this.quectel_btn_rst.TabIndex = 7;
            this.quectel_btn_rst.Text = "Reset";
            this.quectel_btn_rst.UseVisualStyleBackColor = false;
            this.quectel_btn_rst.Click += new System.EventHandler(this.quectel_btn_rst_Click);
            // 
            // groupBox10
            // 
            this.groupBox10.Controls.Add(this.btn_onGPS);
            this.groupBox10.Controls.Add(this.btn_readLBS);
            this.groupBox10.Controls.Add(this.btn_readGPS);
            this.groupBox10.Controls.Add(this.btn_read_band);
            this.groupBox10.Controls.Add(this.btn_GPS10s);
            this.groupBox10.Controls.Add(this.btn_stopGPS);
            this.groupBox10.Controls.Add(this.btn_Reset);
            this.groupBox10.Location = new System.Drawing.Point(9, 347);
            this.groupBox10.Name = "groupBox10";
            this.groupBox10.Size = new System.Drawing.Size(139, 304);
            this.groupBox10.TabIndex = 24;
            this.groupBox10.TabStop = false;
            this.groupBox10.Text = "SIMCOM";
            // 
            // btn_onGPS
            // 
            this.btn_onGPS.Location = new System.Drawing.Point(6, 103);
            this.btn_onGPS.Name = "btn_onGPS";
            this.btn_onGPS.Size = new System.Drawing.Size(127, 35);
            this.btn_onGPS.TabIndex = 16;
            this.btn_onGPS.Text = "Turn On GPS";
            this.btn_onGPS.UseVisualStyleBackColor = true;
            this.btn_onGPS.Click += new System.EventHandler(this.btn_onGPS_Click);
            // 
            // btn_readLBS
            // 
            this.btn_readLBS.Location = new System.Drawing.Point(6, 267);
            this.btn_readLBS.Name = "btn_readLBS";
            this.btn_readLBS.Size = new System.Drawing.Size(127, 35);
            this.btn_readLBS.TabIndex = 15;
            this.btn_readLBS.Text = "Read LBS";
            this.btn_readLBS.UseVisualStyleBackColor = true;
            this.btn_readLBS.Click += new System.EventHandler(this.btn_LBS_Click);
            // 
            // btn_readGPS
            // 
            this.btn_readGPS.Location = new System.Drawing.Point(6, 144);
            this.btn_readGPS.Name = "btn_readGPS";
            this.btn_readGPS.Size = new System.Drawing.Size(127, 35);
            this.btn_readGPS.TabIndex = 17;
            this.btn_readGPS.Text = "Read GPS";
            this.btn_readGPS.UseVisualStyleBackColor = true;
            this.btn_readGPS.Click += new System.EventHandler(this.btn_readGPS_Click);
            // 
            // btn_read_band
            // 
            this.btn_read_band.Location = new System.Drawing.Point(6, 62);
            this.btn_read_band.Name = "btn_read_band";
            this.btn_read_band.Size = new System.Drawing.Size(127, 35);
            this.btn_read_band.TabIndex = 21;
            this.btn_read_band.Text = "Read Band";
            this.btn_read_band.UseVisualStyleBackColor = true;
            this.btn_read_band.Click += new System.EventHandler(this.btn_read_band_Click);
            // 
            // btn_GPS10s
            // 
            this.btn_GPS10s.Location = new System.Drawing.Point(6, 185);
            this.btn_GPS10s.Name = "btn_GPS10s";
            this.btn_GPS10s.Size = new System.Drawing.Size(127, 35);
            this.btn_GPS10s.TabIndex = 18;
            this.btn_GPS10s.Text = "Read GPS 10s";
            this.btn_GPS10s.UseVisualStyleBackColor = true;
            this.btn_GPS10s.Click += new System.EventHandler(this.btn_GPS10s_Click);
            // 
            // btn_stopGPS
            // 
            this.btn_stopGPS.Location = new System.Drawing.Point(6, 226);
            this.btn_stopGPS.Name = "btn_stopGPS";
            this.btn_stopGPS.Size = new System.Drawing.Size(127, 35);
            this.btn_stopGPS.TabIndex = 19;
            this.btn_stopGPS.Text = "Stop Read GPS";
            this.btn_stopGPS.UseVisualStyleBackColor = true;
            this.btn_stopGPS.Click += new System.EventHandler(this.btn_stopGPS_Click);
            // 
            // btn_Reset
            // 
            this.btn_Reset.BackColor = System.Drawing.Color.Tomato;
            this.btn_Reset.Location = new System.Drawing.Point(6, 21);
            this.btn_Reset.Name = "btn_Reset";
            this.btn_Reset.Size = new System.Drawing.Size(127, 35);
            this.btn_Reset.TabIndex = 7;
            this.btn_Reset.Text = "Reset";
            this.btn_Reset.UseVisualStyleBackColor = false;
            this.btn_Reset.Click += new System.EventHandler(this.btn_Reset_Click);
            // 
            // btn_reload
            // 
            this.btn_reload.BackColor = System.Drawing.Color.LightSlateGray;
            this.btn_reload.Location = new System.Drawing.Point(343, 19);
            this.btn_reload.Name = "btn_reload";
            this.btn_reload.Size = new System.Drawing.Size(117, 35);
            this.btn_reload.TabIndex = 23;
            this.btn_reload.Text = "Reload GUI";
            this.btn_reload.UseVisualStyleBackColor = false;
            this.btn_reload.Click += new System.EventHandler(this.btn_reload_Click);
            // 
            // btn_usbesim
            // 
            this.btn_usbesim.BackColor = System.Drawing.Color.Blue;
            this.btn_usbesim.Location = new System.Drawing.Point(343, 60);
            this.btn_usbesim.Name = "btn_usbesim";
            this.btn_usbesim.Size = new System.Drawing.Size(117, 35);
            this.btn_usbesim.TabIndex = 22;
            this.btn_usbesim.Text = "USB eSIM Test";
            this.btn_usbesim.UseVisualStyleBackColor = false;
            this.btn_usbesim.Click += new System.EventHandler(this.btn_usbesim_Click);
            // 
            // btn_simimei
            // 
            this.btn_simimei.Location = new System.Drawing.Point(9, 224);
            this.btn_simimei.Name = "btn_simimei";
            this.btn_simimei.Size = new System.Drawing.Size(179, 35);
            this.btn_simimei.TabIndex = 20;
            this.btn_simimei.Text = "SIM IMEI (AT+CIMI)";
            this.btn_simimei.UseVisualStyleBackColor = true;
            this.btn_simimei.Click += new System.EventHandler(this.btn_simimei_Click);
            // 
            // btn_FunctionOff
            // 
            this.btn_FunctionOff.BackColor = System.Drawing.Color.DarkGray;
            this.btn_FunctionOff.Location = new System.Drawing.Point(192, 142);
            this.btn_FunctionOff.Name = "btn_FunctionOff";
            this.btn_FunctionOff.Size = new System.Drawing.Size(143, 35);
            this.btn_FunctionOff.TabIndex = 14;
            this.btn_FunctionOff.Text = "Function Off";
            this.btn_FunctionOff.UseVisualStyleBackColor = false;
            this.btn_FunctionOff.Click += new System.EventHandler(this.btn_FunctionOff_Click);
            // 
            // btn_FuncOn
            // 
            this.btn_FuncOn.BackColor = System.Drawing.Color.SpringGreen;
            this.btn_FuncOn.Location = new System.Drawing.Point(192, 101);
            this.btn_FuncOn.Name = "btn_FuncOn";
            this.btn_FuncOn.Size = new System.Drawing.Size(143, 35);
            this.btn_FuncOn.TabIndex = 13;
            this.btn_FuncOn.Text = "Function On";
            this.btn_FuncOn.UseVisualStyleBackColor = false;
            this.btn_FuncOn.Click += new System.EventHandler(this.btn_FuncOn_Click);
            // 
            // btn_FuncCheck
            // 
            this.btn_FuncCheck.Location = new System.Drawing.Point(192, 183);
            this.btn_FuncCheck.Name = "btn_FuncCheck";
            this.btn_FuncCheck.Size = new System.Drawing.Size(143, 35);
            this.btn_FuncCheck.TabIndex = 12;
            this.btn_FuncCheck.Text = "Check Function";
            this.btn_FuncCheck.UseVisualStyleBackColor = true;
            this.btn_FuncCheck.Click += new System.EventHandler(this.btn_FuncCheck_Click);
            // 
            // btn_ReadBatt
            // 
            this.btn_ReadBatt.Location = new System.Drawing.Point(9, 265);
            this.btn_ReadBatt.Name = "btn_ReadBatt";
            this.btn_ReadBatt.Size = new System.Drawing.Size(179, 35);
            this.btn_ReadBatt.TabIndex = 1;
            this.btn_ReadBatt.Text = "Read Battery";
            this.btn_ReadBatt.UseVisualStyleBackColor = true;
            this.btn_ReadBatt.Click += new System.EventHandler(this.btn_ReadBatt_Click);
            // 
            // btn_callAns
            // 
            this.btn_callAns.Location = new System.Drawing.Point(194, 224);
            this.btn_callAns.Name = "btn_callAns";
            this.btn_callAns.Size = new System.Drawing.Size(143, 35);
            this.btn_callAns.TabIndex = 11;
            this.btn_callAns.Text = "Call Answer";
            this.btn_callAns.UseVisualStyleBackColor = true;
            this.btn_callAns.Click += new System.EventHandler(this.btn_callAns_Click);
            // 
            // btn_callHang
            // 
            this.btn_callHang.Location = new System.Drawing.Point(192, 265);
            this.btn_callHang.Name = "btn_callHang";
            this.btn_callHang.Size = new System.Drawing.Size(143, 35);
            this.btn_callHang.TabIndex = 10;
            this.btn_callHang.Text = "Call Hang Up";
            this.btn_callHang.UseVisualStyleBackColor = true;
            this.btn_callHang.Click += new System.EventHandler(this.btn_callHang_Click);
            // 
            // btn_DisEcho
            // 
            this.btn_DisEcho.Location = new System.Drawing.Point(194, 60);
            this.btn_DisEcho.Name = "btn_DisEcho";
            this.btn_DisEcho.Size = new System.Drawing.Size(143, 35);
            this.btn_DisEcho.TabIndex = 9;
            this.btn_DisEcho.Text = "Disable Echo";
            this.btn_DisEcho.UseVisualStyleBackColor = true;
            this.btn_DisEcho.Click += new System.EventHandler(this.btn_DisEcho_Click);
            // 
            // btn_enEcho
            // 
            this.btn_enEcho.Location = new System.Drawing.Point(192, 19);
            this.btn_enEcho.Name = "btn_enEcho";
            this.btn_enEcho.Size = new System.Drawing.Size(143, 35);
            this.btn_enEcho.TabIndex = 8;
            this.btn_enEcho.Text = "Enable Echo";
            this.btn_enEcho.UseVisualStyleBackColor = true;
            this.btn_enEcho.Click += new System.EventHandler(this.btn_enEcho_Click);
            // 
            // btn_ReadIMEI
            // 
            this.btn_ReadIMEI.Location = new System.Drawing.Point(9, 183);
            this.btn_ReadIMEI.Name = "btn_ReadIMEI";
            this.btn_ReadIMEI.Size = new System.Drawing.Size(179, 35);
            this.btn_ReadIMEI.TabIndex = 6;
            this.btn_ReadIMEI.Text = "Read Product S.No ID";
            this.btn_ReadIMEI.UseVisualStyleBackColor = true;
            this.btn_ReadIMEI.Click += new System.EventHandler(this.btn_ReadIMEI_Click);
            // 
            // btn_CSQ
            // 
            this.btn_CSQ.Location = new System.Drawing.Point(9, 142);
            this.btn_CSQ.Name = "btn_CSQ";
            this.btn_CSQ.Size = new System.Drawing.Size(177, 35);
            this.btn_CSQ.TabIndex = 5;
            this.btn_CSQ.Text = "Signal Quality (AT+CSQ)";
            this.btn_CSQ.UseVisualStyleBackColor = true;
            this.btn_CSQ.Click += new System.EventHandler(this.btn_CSQ_Click);
            // 
            // btn_checkPin
            // 
            this.btn_checkPin.Location = new System.Drawing.Point(9, 101);
            this.btn_checkPin.Name = "btn_checkPin";
            this.btn_checkPin.Size = new System.Drawing.Size(179, 35);
            this.btn_checkPin.TabIndex = 4;
            this.btn_checkPin.Text = "Check SIM (AT+CPIN?)";
            this.btn_checkPin.UseVisualStyleBackColor = true;
            this.btn_checkPin.Click += new System.EventHandler(this.btn_checkPin_Click);
            // 
            // btn_ReadDeviceModel
            // 
            this.btn_ReadDeviceModel.Location = new System.Drawing.Point(9, 60);
            this.btn_ReadDeviceModel.Name = "btn_ReadDeviceModel";
            this.btn_ReadDeviceModel.Size = new System.Drawing.Size(179, 35);
            this.btn_ReadDeviceModel.TabIndex = 2;
            this.btn_ReadDeviceModel.Text = "Product Info (ATI)";
            this.btn_ReadDeviceModel.UseVisualStyleBackColor = true;
            this.btn_ReadDeviceModel.Click += new System.EventHandler(this.btn_ReadDeviceModel_Click);
            // 
            // btn_ReadInfo
            // 
            this.btn_ReadInfo.BackColor = System.Drawing.Color.Tan;
            this.btn_ReadInfo.Location = new System.Drawing.Point(9, 19);
            this.btn_ReadInfo.Name = "btn_ReadInfo";
            this.btn_ReadInfo.Size = new System.Drawing.Size(179, 35);
            this.btn_ReadInfo.TabIndex = 0;
            this.btn_ReadInfo.Text = "Read All Info";
            this.btn_ReadInfo.UseVisualStyleBackColor = false;
            this.btn_ReadInfo.Click += new System.EventHandler(this.btn_ReadInfo_Click);
            // 
            // btn_MQTT_pub_7020
            // 
            this.btn_MQTT_pub_7020.Controls.Add(this.tab_Info);
            this.btn_MQTT_pub_7020.Controls.Add(this.tab_cmd);
            this.btn_MQTT_pub_7020.Controls.Add(this.tab_SMSCall);
            this.btn_MQTT_pub_7020.Controls.Add(this.tab_TCP_MQTT);
            this.btn_MQTT_pub_7020.Controls.Add(this.tab7020E);
            this.btn_MQTT_pub_7020.Controls.Add(this.tab_about);
            this.btn_MQTT_pub_7020.Location = new System.Drawing.Point(7, 98);
            this.btn_MQTT_pub_7020.Name = "btn_MQTT_pub_7020";
            this.btn_MQTT_pub_7020.SelectedIndex = 0;
            this.btn_MQTT_pub_7020.Size = new System.Drawing.Size(492, 686);
            this.btn_MQTT_pub_7020.TabIndex = 5;
            // 
            // tab7020E
            // 
            this.tab7020E.Controls.Add(this.groupBox9);
            this.tab7020E.Controls.Add(this.groupBox8);
            this.tab7020E.Controls.Add(this.groupBox5);
            this.tab7020E.Location = new System.Drawing.Point(4, 25);
            this.tab7020E.Name = "tab7020E";
            this.tab7020E.Size = new System.Drawing.Size(484, 657);
            this.tab7020E.TabIndex = 7;
            this.tab7020E.Text = "SIM7020E MQTT";
            this.tab7020E.UseVisualStyleBackColor = true;
            // 
            // groupBox9
            // 
            this.groupBox9.Controls.Add(this.label41);
            this.groupBox9.Controls.Add(this.checked_Pub_Retained_7020);
            this.groupBox9.Controls.Add(this.label42);
            this.groupBox9.Controls.Add(this.cb_Pub_QoS_7020);
            this.groupBox9.Controls.Add(this.label43);
            this.groupBox9.Controls.Add(this.txt_MQTT_pubMsg_7020);
            this.groupBox9.Controls.Add(this.button4);
            this.groupBox9.Controls.Add(this.label44);
            this.groupBox9.Controls.Add(this.txt_MQTT_PubTopic_7020);
            this.groupBox9.Controls.Add(this.btn_MQTTSub_7020);
            this.groupBox9.Controls.Add(this.label45);
            this.groupBox9.Controls.Add(this.txt_MQTT_SubTopic_7020);
            this.groupBox9.Location = new System.Drawing.Point(9, 421);
            this.groupBox9.Name = "groupBox9";
            this.groupBox9.Size = new System.Drawing.Size(469, 240);
            this.groupBox9.TabIndex = 24;
            this.groupBox9.TabStop = false;
            this.groupBox9.Text = "Subscribe/Publish";
            // 
            // label41
            // 
            this.label41.AutoSize = true;
            this.label41.Font = new System.Drawing.Font("Microsoft Sans Serif", 7.8F, System.Drawing.FontStyle.Regular, System.Drawing.GraphicsUnit.Point, ((byte)(0)));
            this.label41.Location = new System.Drawing.Point(207, 94);
            this.label41.Margin = new System.Windows.Forms.Padding(4, 0, 4, 0);
            this.label41.Name = "label41";
            this.label41.Size = new System.Drawing.Size(65, 17);
            this.label41.TabIndex = 33;
            this.label41.Text = "Retained";
            // 
            // checked_Pub_Retained_7020
            // 
            this.checked_Pub_Retained_7020.AutoSize = true;
            this.checked_Pub_Retained_7020.CheckAlign = System.Drawing.ContentAlignment.MiddleRight;
            this.checked_Pub_Retained_7020.Location = new System.Drawing.Point(322, 95);
            this.checked_Pub_Retained_7020.Name = "checked_Pub_Retained_7020";
            this.checked_Pub_Retained_7020.Size = new System.Drawing.Size(18, 17);
            this.checked_Pub_Retained_7020.TabIndex = 32;
            this.checked_Pub_Retained_7020.UseVisualStyleBackColor = true;
            // 
            // label42
            // 
            this.label42.AutoSize = true;
            this.label42.Font = new System.Drawing.Font("Microsoft Sans Serif", 7.8F, System.Drawing.FontStyle.Regular, System.Drawing.GraphicsUnit.Point, ((byte)(0)));
            this.label42.Location = new System.Drawing.Point(11, 94);
            this.label42.Margin = new System.Windows.Forms.Padding(4, 0, 4, 0);
            this.label42.Name = "label42";
            this.label42.Size = new System.Drawing.Size(36, 17);
            this.label42.TabIndex = 36;
            this.label42.Text = "QoS";
            // 
            // cb_Pub_QoS_7020
            // 
            this.cb_Pub_QoS_7020.FormattingEnabled = true;
            this.cb_Pub_QoS_7020.Items.AddRange(new object[] {
            "0",
            "1"});
            this.cb_Pub_QoS_7020.Location = new System.Drawing.Point(96, 91);
            this.cb_Pub_QoS_7020.Margin = new System.Windows.Forms.Padding(4);
            this.cb_Pub_QoS_7020.Name = "cb_Pub_QoS_7020";
            this.cb_Pub_QoS_7020.Size = new System.Drawing.Size(77, 24);
            this.cb_Pub_QoS_7020.TabIndex = 33;
            this.cb_Pub_QoS_7020.Text = "1";
            // 
            // label43
            // 
            this.label43.AutoSize = true;
            this.label43.Font = new System.Drawing.Font("Microsoft Sans Serif", 7.8F, System.Drawing.FontStyle.Regular, System.Drawing.GraphicsUnit.Point, ((byte)(0)));
            this.label43.Location = new System.Drawing.Point(8, 122);
            this.label43.Margin = new System.Windows.Forms.Padding(4, 0, 4, 0);
            this.label43.Name = "label43";
            this.label43.Size = new System.Drawing.Size(65, 17);
            this.label43.TabIndex = 32;
            this.label43.Text = "Message";
            // 
            // txt_MQTT_pubMsg_7020
            // 
            this.txt_MQTT_pubMsg_7020.Location = new System.Drawing.Point(96, 122);
            this.txt_MQTT_pubMsg_7020.Name = "txt_MQTT_pubMsg_7020";
            this.txt_MQTT_pubMsg_7020.Size = new System.Drawing.Size(368, 112);
            this.txt_MQTT_pubMsg_7020.TabIndex = 32;
            this.txt_MQTT_pubMsg_7020.Text = "linhkienthuduc.com";
            // 
            // button4
            // 
            this.button4.Location = new System.Drawing.Point(368, 62);
            this.button4.Margin = new System.Windows.Forms.Padding(4);
            this.button4.Name = "button4";
            this.button4.Size = new System.Drawing.Size(94, 28);
            this.button4.TabIndex = 35;
            this.button4.Text = "Publish";
            this.button4.UseVisualStyleBackColor = true;
            this.button4.Click += new System.EventHandler(this.button4_Click);
            // 
            // label44
            // 
            this.label44.AutoSize = true;
            this.label44.Font = new System.Drawing.Font("Microsoft Sans Serif", 7.8F, System.Drawing.FontStyle.Regular, System.Drawing.GraphicsUnit.Point, ((byte)(0)));
            this.label44.Location = new System.Drawing.Point(8, 62);
            this.label44.Margin = new System.Windows.Forms.Padding(4, 0, 4, 0);
            this.label44.Name = "label44";
            this.label44.Size = new System.Drawing.Size(43, 17);
            this.label44.TabIndex = 33;
            this.label44.Text = "Topic";
            // 
            // txt_MQTT_PubTopic_7020
            // 
            this.txt_MQTT_PubTopic_7020.Location = new System.Drawing.Point(95, 62);
            this.txt_MQTT_PubTopic_7020.Name = "txt_MQTT_PubTopic_7020";
            this.txt_MQTT_PubTopic_7020.Size = new System.Drawing.Size(247, 22);
            this.txt_MQTT_PubTopic_7020.TabIndex = 34;
            // 
            // btn_MQTTSub_7020
            // 
            this.btn_MQTTSub_7020.Location = new System.Drawing.Point(369, 26);
            this.btn_MQTTSub_7020.Margin = new System.Windows.Forms.Padding(4);
            this.btn_MQTTSub_7020.Name = "btn_MQTTSub_7020";
            this.btn_MQTTSub_7020.Size = new System.Drawing.Size(94, 28);
            this.btn_MQTTSub_7020.TabIndex = 32;
            this.btn_MQTTSub_7020.Text = "Subscribe";
            this.btn_MQTTSub_7020.UseVisualStyleBackColor = true;
            this.btn_MQTTSub_7020.Click += new System.EventHandler(this.btn_MQTTSub_7020_Click);
            // 
            // label45
            // 
            this.label45.AutoSize = true;
            this.label45.Font = new System.Drawing.Font("Microsoft Sans Serif", 7.8F, System.Drawing.FontStyle.Regular, System.Drawing.GraphicsUnit.Point, ((byte)(0)));
            this.label45.Location = new System.Drawing.Point(7, 26);
            this.label45.Margin = new System.Windows.Forms.Padding(4, 0, 4, 0);
            this.label45.Name = "label45";
            this.label45.Size = new System.Drawing.Size(43, 17);
            this.label45.TabIndex = 32;
            this.label45.Text = "Topic";
            // 
            // txt_MQTT_SubTopic_7020
            // 
            this.txt_MQTT_SubTopic_7020.Location = new System.Drawing.Point(96, 29);
            this.txt_MQTT_SubTopic_7020.Name = "txt_MQTT_SubTopic_7020";
            this.txt_MQTT_SubTopic_7020.Size = new System.Drawing.Size(246, 22);
            this.txt_MQTT_SubTopic_7020.TabIndex = 32;
            // 
            // groupBox8
            // 
            this.groupBox8.Controls.Add(this.label27);
            this.groupBox8.Controls.Add(this.checked_MQTT_cleansession_7020);
            this.groupBox8.Controls.Add(this.label32);
            this.groupBox8.Controls.Add(this.label33);
            this.groupBox8.Controls.Add(this.txt_MQTT_pass_7020);
            this.groupBox8.Controls.Add(this.txt_MQTT_user_7020);
            this.groupBox8.Controls.Add(this.btn_MQTT_genID_7020);
            this.groupBox8.Controls.Add(this.txt_MQTT_KeepAlive_7020);
            this.groupBox8.Controls.Add(this.label34);
            this.groupBox8.Controls.Add(this.txt_MQTT_deviceID_7020);
            this.groupBox8.Controls.Add(this.label40);
            this.groupBox8.Location = new System.Drawing.Point(8, 164);
            this.groupBox8.Name = "groupBox8";
            this.groupBox8.Size = new System.Drawing.Size(465, 257);
            this.groupBox8.TabIndex = 23;
            this.groupBox8.TabStop = false;
            this.groupBox8.Text = "Parameter";
            // 
            // label27
            // 
            this.label27.AutoSize = true;
            this.label27.Font = new System.Drawing.Font("Microsoft Sans Serif", 7.8F, System.Drawing.FontStyle.Regular, System.Drawing.GraphicsUnit.Point, ((byte)(0)));
            this.label27.Location = new System.Drawing.Point(218, 84);
            this.label27.Margin = new System.Windows.Forms.Padding(4, 0, 4, 0);
            this.label27.Name = "label27";
            this.label27.Size = new System.Drawing.Size(98, 17);
            this.label27.TabIndex = 37;
            this.label27.Text = "Clean Session";
            // 
            // checked_MQTT_cleansession_7020
            // 
            this.checked_MQTT_cleansession_7020.AutoSize = true;
            this.checked_MQTT_cleansession_7020.CheckAlign = System.Drawing.ContentAlignment.MiddleRight;
            this.checked_MQTT_cleansession_7020.Checked = true;
            this.checked_MQTT_cleansession_7020.CheckState = System.Windows.Forms.CheckState.Checked;
            this.checked_MQTT_cleansession_7020.Location = new System.Drawing.Point(323, 84);
            this.checked_MQTT_cleansession_7020.Name = "checked_MQTT_cleansession_7020";
            this.checked_MQTT_cleansession_7020.Size = new System.Drawing.Size(18, 17);
            this.checked_MQTT_cleansession_7020.TabIndex = 36;
            this.checked_MQTT_cleansession_7020.UseVisualStyleBackColor = true;
            // 
            // label32
            // 
            this.label32.AutoSize = true;
            this.label32.Font = new System.Drawing.Font("Microsoft Sans Serif", 7.8F, System.Drawing.FontStyle.Regular, System.Drawing.GraphicsUnit.Point, ((byte)(0)));
            this.label32.Location = new System.Drawing.Point(218, 52);
            this.label32.Margin = new System.Windows.Forms.Padding(4, 0, 4, 0);
            this.label32.Name = "label32";
            this.label32.Size = new System.Drawing.Size(69, 17);
            this.label32.TabIndex = 35;
            this.label32.Text = "Password";
            // 
            // label33
            // 
            this.label33.AutoSize = true;
            this.label33.Font = new System.Drawing.Font("Microsoft Sans Serif", 7.8F, System.Drawing.FontStyle.Regular, System.Drawing.GraphicsUnit.Point, ((byte)(0)));
            this.label33.Location = new System.Drawing.Point(3, 52);
            this.label33.Margin = new System.Windows.Forms.Padding(4, 0, 4, 0);
            this.label33.Name = "label33";
            this.label33.Size = new System.Drawing.Size(38, 17);
            this.label33.TabIndex = 34;
            this.label33.Text = "User";
            // 
            // txt_MQTT_pass_7020
            // 
            this.txt_MQTT_pass_7020.Location = new System.Drawing.Point(323, 49);
            this.txt_MQTT_pass_7020.Name = "txt_MQTT_pass_7020";
            this.txt_MQTT_pass_7020.Size = new System.Drawing.Size(136, 22);
            this.txt_MQTT_pass_7020.TabIndex = 33;
            // 
            // txt_MQTT_user_7020
            // 
            this.txt_MQTT_user_7020.Location = new System.Drawing.Point(92, 49);
            this.txt_MQTT_user_7020.Name = "txt_MQTT_user_7020";
            this.txt_MQTT_user_7020.Size = new System.Drawing.Size(121, 22);
            this.txt_MQTT_user_7020.TabIndex = 32;
            // 
            // btn_MQTT_genID_7020
            // 
            this.btn_MQTT_genID_7020.Location = new System.Drawing.Point(354, 15);
            this.btn_MQTT_genID_7020.Margin = new System.Windows.Forms.Padding(4);
            this.btn_MQTT_genID_7020.Name = "btn_MQTT_genID_7020";
            this.btn_MQTT_genID_7020.Size = new System.Drawing.Size(104, 28);
            this.btn_MQTT_genID_7020.TabIndex = 11;
            this.btn_MQTT_genID_7020.Text = "Generate";
            this.btn_MQTT_genID_7020.UseVisualStyleBackColor = true;
            this.btn_MQTT_genID_7020.Click += new System.EventHandler(this.btn_MQTT_genID_7020_Click);
            // 
            // txt_MQTT_KeepAlive_7020
            // 
            this.txt_MQTT_KeepAlive_7020.Location = new System.Drawing.Point(92, 79);
            this.txt_MQTT_KeepAlive_7020.Name = "txt_MQTT_KeepAlive_7020";
            this.txt_MQTT_KeepAlive_7020.Size = new System.Drawing.Size(119, 22);
            this.txt_MQTT_KeepAlive_7020.TabIndex = 31;
            this.txt_MQTT_KeepAlive_7020.Text = "60";
            // 
            // label34
            // 
            this.label34.AutoSize = true;
            this.label34.Font = new System.Drawing.Font("Microsoft Sans Serif", 7.8F, System.Drawing.FontStyle.Regular, System.Drawing.GraphicsUnit.Point, ((byte)(0)));
            this.label34.Location = new System.Drawing.Point(4, 80);
            this.label34.Margin = new System.Windows.Forms.Padding(4, 0, 4, 0);
            this.label34.Name = "label34";
            this.label34.Size = new System.Drawing.Size(75, 17);
            this.label34.TabIndex = 30;
            this.label34.Text = "Keep Alive";
            // 
            // txt_MQTT_deviceID_7020
            // 
            this.txt_MQTT_deviceID_7020.Location = new System.Drawing.Point(92, 18);
            this.txt_MQTT_deviceID_7020.Name = "txt_MQTT_deviceID_7020";
            this.txt_MQTT_deviceID_7020.Size = new System.Drawing.Size(223, 22);
            this.txt_MQTT_deviceID_7020.TabIndex = 19;
            // 
            // label40
            // 
            this.label40.AutoSize = true;
            this.label40.Font = new System.Drawing.Font("Microsoft Sans Serif", 7.8F, System.Drawing.FontStyle.Regular, System.Drawing.GraphicsUnit.Point, ((byte)(0)));
            this.label40.Location = new System.Drawing.Point(3, 21);
            this.label40.Margin = new System.Windows.Forms.Padding(4, 0, 4, 0);
            this.label40.Name = "label40";
            this.label40.Size = new System.Drawing.Size(68, 17);
            this.label40.TabIndex = 18;
            this.label40.Text = "Device ID";
            // 
            // groupBox5
            // 
            this.groupBox5.Controls.Add(this.btn_MQTTStop_7020);
            this.groupBox5.Controls.Add(this.btn_MQTTConnect_7020);
            this.groupBox5.Controls.Add(this.label30);
            this.groupBox5.Controls.Add(this.txt_MQTT_broker_7020);
            this.groupBox5.Controls.Add(this.label31);
            this.groupBox5.Controls.Add(this.txt_MQTT_Port_7020);
            this.groupBox5.Location = new System.Drawing.Point(8, 3);
            this.groupBox5.Name = "groupBox5";
            this.groupBox5.Size = new System.Drawing.Size(465, 160);
            this.groupBox5.TabIndex = 22;
            this.groupBox5.TabStop = false;
            this.groupBox5.Text = "Server";
            // 
            // btn_MQTTStop_7020
            // 
            this.btn_MQTTStop_7020.Location = new System.Drawing.Point(354, 122);
            this.btn_MQTTStop_7020.Margin = new System.Windows.Forms.Padding(4);
            this.btn_MQTTStop_7020.Name = "btn_MQTTStop_7020";
            this.btn_MQTTStop_7020.Size = new System.Drawing.Size(104, 28);
            this.btn_MQTTStop_7020.TabIndex = 41;
            this.btn_MQTTStop_7020.Text = "Stop";
            this.btn_MQTTStop_7020.UseVisualStyleBackColor = true;
            // 
            // btn_MQTTConnect_7020
            // 
            this.btn_MQTTConnect_7020.Location = new System.Drawing.Point(354, 86);
            this.btn_MQTTConnect_7020.Margin = new System.Windows.Forms.Padding(4);
            this.btn_MQTTConnect_7020.Name = "btn_MQTTConnect_7020";
            this.btn_MQTTConnect_7020.Size = new System.Drawing.Size(104, 28);
            this.btn_MQTTConnect_7020.TabIndex = 32;
            this.btn_MQTTConnect_7020.Text = "Connect";
            this.btn_MQTTConnect_7020.UseVisualStyleBackColor = true;
            this.btn_MQTTConnect_7020.Click += new System.EventHandler(this.btn_MQTTConnect_7020_Click);
            // 
            // label30
            // 
            this.label30.AutoSize = true;
            this.label30.Font = new System.Drawing.Font("Microsoft Sans Serif", 7.8F, System.Drawing.FontStyle.Regular, System.Drawing.GraphicsUnit.Point, ((byte)(0)));
            this.label30.Location = new System.Drawing.Point(9, 26);
            this.label30.Margin = new System.Windows.Forms.Padding(4, 0, 4, 0);
            this.label30.Name = "label30";
            this.label30.Size = new System.Drawing.Size(72, 17);
            this.label30.TabIndex = 15;
            this.label30.Text = "IP/Domain";
            // 
            // txt_MQTT_broker_7020
            // 
            this.txt_MQTT_broker_7020.Location = new System.Drawing.Point(92, 21);
            this.txt_MQTT_broker_7020.Name = "txt_MQTT_broker_7020";
            this.txt_MQTT_broker_7020.Size = new System.Drawing.Size(366, 22);
            this.txt_MQTT_broker_7020.TabIndex = 14;
            this.txt_MQTT_broker_7020.Text = "test.mosquitto.org";
            // 
            // label31
            // 
            this.label31.AutoSize = true;
            this.label31.Font = new System.Drawing.Font("Microsoft Sans Serif", 7.8F, System.Drawing.FontStyle.Regular, System.Drawing.GraphicsUnit.Point, ((byte)(0)));
            this.label31.Location = new System.Drawing.Point(9, 53);
            this.label31.Margin = new System.Windows.Forms.Padding(4, 0, 4, 0);
            this.label31.Name = "label31";
            this.label31.Size = new System.Drawing.Size(34, 17);
            this.label31.TabIndex = 16;
            this.label31.Text = "Port";
            // 
            // txt_MQTT_Port_7020
            // 
            this.txt_MQTT_Port_7020.Location = new System.Drawing.Point(92, 49);
            this.txt_MQTT_Port_7020.Name = "txt_MQTT_Port_7020";
            this.txt_MQTT_Port_7020.Size = new System.Drawing.Size(87, 22);
            this.txt_MQTT_Port_7020.TabIndex = 17;
            this.txt_MQTT_Port_7020.Text = "1883";
            // 
            // lynq_gps_off
            // 
            this.lynq_gps_off.Location = new System.Drawing.Point(6, 102);
            this.lynq_gps_off.Name = "lynq_gps_off";
            this.lynq_gps_off.Size = new System.Drawing.Size(147, 35);
            this.lynq_gps_off.TabIndex = 24;
            this.lynq_gps_off.Text = "Turn Off GPS";
            this.lynq_gps_off.UseVisualStyleBackColor = true;
            this.lynq_gps_off.Click += new System.EventHandler(this.lynq_gps_off_Click);
            // 
            // FormMain
            // 
            this.AutoScaleDimensions = new System.Drawing.SizeF(8F, 16F);
            this.AutoScaleMode = System.Windows.Forms.AutoScaleMode.Font;
            this.ClientSize = new System.Drawing.Size(1041, 813);
            this.Controls.Add(this.statusStrip1);
            this.Controls.Add(this.groupBox1);
            this.Controls.Add(this.btn_MQTT_pub_7020);
            this.Controls.Add(this.groupConsole);
            this.FormBorderStyle = System.Windows.Forms.FormBorderStyle.FixedDialog;
            this.Icon = ((System.Drawing.Icon)(resources.GetObject("$this.Icon")));
            this.Margin = new System.Windows.Forms.Padding(4);
            this.Name = "FormMain";
            this.Text = "AT Command Test - Linh Kiện Thủ Đức";
            this.groupConsole.ResumeLayout(false);
            this.groupBox1.ResumeLayout(false);
            this.groupBox1.PerformLayout();
            this.statusStrip1.ResumeLayout(false);
            this.statusStrip1.PerformLayout();
            this.tab_about.ResumeLayout(false);
            this.tab_TCP_MQTT.ResumeLayout(false);
            this.groupBox4.ResumeLayout(false);
            this.groupBox4.PerformLayout();
            this.groupBox3.ResumeLayout(false);
            this.groupBox3.PerformLayout();
            this.groupBox2.ResumeLayout(false);
            this.groupBox2.PerformLayout();
            this.tab_SMSCall.ResumeLayout(false);
            this.groupBox7.ResumeLayout(false);
            this.groupBox7.PerformLayout();
            this.groupBox6.ResumeLayout(false);
            this.groupBox6.PerformLayout();
            this.tab_cmd.ResumeLayout(false);
            this.tab_cmd.PerformLayout();
            this.tab_Info.ResumeLayout(false);
            this.groupBox12.ResumeLayout(false);
            this.groupBox11.ResumeLayout(false);
            this.groupBox10.ResumeLayout(false);
            this.btn_MQTT_pub_7020.ResumeLayout(false);
            this.tab7020E.ResumeLayout(false);
            this.groupBox9.ResumeLayout(false);
            this.groupBox9.PerformLayout();
            this.groupBox8.ResumeLayout(false);
            this.groupBox8.PerformLayout();
            this.groupBox5.ResumeLayout(false);
            this.groupBox5.PerformLayout();
            this.ResumeLayout(false);
            this.PerformLayout();

        }

        #endregion
        private System.Windows.Forms.RichTextBox console;
        private System.Windows.Forms.Button connect;
        private System.Windows.Forms.GroupBox groupConsole;
        private System.Windows.Forms.Button btnClrConsole;
        private System.ComponentModel.BackgroundWorker backgroundWorker1;
        private System.Windows.Forms.ComboBox listBaud;
        private System.Windows.Forms.ComboBox listCOM;
        private System.Windows.Forms.Label label2;
        private System.Windows.Forms.Label label1;
        private System.Windows.Forms.Button btn_Refresh;
        private System.Windows.Forms.GroupBox groupBox1;
        private System.Windows.Forms.StatusStrip statusStrip1;
        private System.Windows.Forms.ToolStripStatusLabel st_connection;
        private System.Windows.Forms.ToolStripStatusLabel st_DeviceModel;
        private System.Windows.Forms.ToolStripStatusLabel st_Manufacture;
        private System.Windows.Forms.ToolStripStatusLabel toolStripStatusLabel1;
        private System.Windows.Forms.TabPage tab_about;
        private System.Windows.Forms.Label label26;
        private System.Windows.Forms.TabPage tab_TCP_MQTT;
        private System.Windows.Forms.GroupBox groupBox4;
        private System.Windows.Forms.Label label20;
        private System.Windows.Forms.CheckBox checked_Pub_Retained;
        private System.Windows.Forms.Label label19;
        private System.Windows.Forms.ComboBox cb_Pub_QoS;
        private System.Windows.Forms.Label label18;
        private System.Windows.Forms.RichTextBox txt_MQTT_pubMsg;
        private System.Windows.Forms.Button btn_MQTT_pub;
        private System.Windows.Forms.Label label11;
        private System.Windows.Forms.TextBox txt_MQTT_PubTopic;
        private System.Windows.Forms.Button btn_MQTTSub;
        private System.Windows.Forms.Label label10;
        private System.Windows.Forms.TextBox txt_MQTT_SubTopic;
        private System.Windows.Forms.GroupBox groupBox3;
        private System.Windows.Forms.Label label22;
        private System.Windows.Forms.Label label21;
        private System.Windows.Forms.TextBox txt_MQTT_pass;
        private System.Windows.Forms.TextBox txt_MQTT_user;
        private System.Windows.Forms.Button btn_MQTT_genID;
        private System.Windows.Forms.TextBox txt_MQTT_KeepAlive;
        private System.Windows.Forms.Label label17;
        private System.Windows.Forms.Label label16;
        private System.Windows.Forms.CheckBox checked_MQTT_cleansession;
        private System.Windows.Forms.Label label15;
        private System.Windows.Forms.CheckBox check_MQTT_retained;
        private System.Windows.Forms.RichTextBox txt_MQTT_willmsg;
        private System.Windows.Forms.Label label14;
        private System.Windows.Forms.TextBox txt_MQTT_willTopic;
        private System.Windows.Forms.Label label13;
        private System.Windows.Forms.Label label12;
        private System.Windows.Forms.TextBox txt_MQTT_deviceID;
        private System.Windows.Forms.Label label9;
        private System.Windows.Forms.CheckBox check_MQTT_willFlag;
        private System.Windows.Forms.GroupBox groupBox2;
        private System.Windows.Forms.Button btn_MQTTStop;
        private System.Windows.Forms.CheckBox check_mqtt_KeyFile;
        private System.Windows.Forms.CheckBox check_mqtt_CertFile;
        private System.Windows.Forms.CheckBox check_mqtt_CAFile;
        private System.Windows.Forms.TextBox txt_mqtt_KeyFile;
        private System.Windows.Forms.TextBox txt_mqtt_CertFile;
        private System.Windows.Forms.Label label25;
        private System.Windows.Forms.Label label24;
        private System.Windows.Forms.Label label23;
        private System.Windows.Forms.TextBox txt_mqtt_CAFile;
        private System.Windows.Forms.Button btn_MQTTConnect;
        private System.Windows.Forms.ComboBox cb_MQTTMode;
        private System.Windows.Forms.Label label7;
        private System.Windows.Forms.TextBox txt_MQTT_broker;
        private System.Windows.Forms.Label label8;
        private System.Windows.Forms.TextBox txt_MQTT_Port;
        private System.Windows.Forms.TabPage tab_SMSCall;
        private System.Windows.Forms.GroupBox groupBox7;
        private System.Windows.Forms.Label label4;
        private System.Windows.Forms.TextBox txt_SMS_Phone;
        private System.Windows.Forms.Button btn_SMS;
        private System.Windows.Forms.Label label5;
        private System.Windows.Forms.RichTextBox txt_SMS_Msg;
        private System.Windows.Forms.GroupBox groupBox6;
        private System.Windows.Forms.TextBox txt_callPhone;
        private System.Windows.Forms.Label label6;
        private System.Windows.Forms.Button btnAnswer;
        private System.Windows.Forms.Button btn_Call;
        private System.Windows.Forms.Button btn_CallHangUp;
        private System.Windows.Forms.TabPage tab_cmd;
        private System.Windows.Forms.Label lb_ATCmdDesc_Detail;
        private System.Windows.Forms.Label lb_ATCmdDesc;
        private System.Windows.Forms.Button btn_Send;
        private System.Windows.Forms.GroupBox userCmd_Group;
        private System.Windows.Forms.TextBox txt_ATCommand;
        private System.Windows.Forms.ComboBox cb_ATCommand;
        private System.Windows.Forms.Label label3;
        private System.Windows.Forms.TabPage tab_Info;
        private System.Windows.Forms.Button btn_stopGPS;
        private System.Windows.Forms.Button btn_GPS10s;
        private System.Windows.Forms.Button btn_readGPS;
        private System.Windows.Forms.Button btn_onGPS;
        private System.Windows.Forms.Button btn_readLBS;
        private System.Windows.Forms.Button btn_FunctionOff;
        private System.Windows.Forms.Button btn_FuncOn;
        private System.Windows.Forms.Button btn_FuncCheck;
        private System.Windows.Forms.Button btn_callAns;
        private System.Windows.Forms.Button btn_callHang;
        private System.Windows.Forms.Button btn_DisEcho;
        private System.Windows.Forms.Button btn_enEcho;
        private System.Windows.Forms.Button btn_Reset;
        private System.Windows.Forms.Button btn_ReadIMEI;
        private System.Windows.Forms.Button btn_CSQ;
        private System.Windows.Forms.Button btn_checkPin;
        private System.Windows.Forms.Button btn_ReadDeviceModel;
        private System.Windows.Forms.Button btn_ReadBatt;
        private System.Windows.Forms.Button btn_ReadInfo;
        private System.Windows.Forms.TabControl btn_MQTT_pub_7020;
        private System.Windows.Forms.TabPage tab7020E;
        private System.Windows.Forms.GroupBox groupBox5;
        private System.Windows.Forms.Button btn_MQTTStop_7020;
        private System.Windows.Forms.Button btn_MQTTConnect_7020;
        private System.Windows.Forms.Label label30;
        private System.Windows.Forms.TextBox txt_MQTT_broker_7020;
        private System.Windows.Forms.Label label31;
        private System.Windows.Forms.TextBox txt_MQTT_Port_7020;
        private System.Windows.Forms.GroupBox groupBox8;
        private System.Windows.Forms.Label label32;
        private System.Windows.Forms.Label label33;
        private System.Windows.Forms.TextBox txt_MQTT_pass_7020;
        private System.Windows.Forms.TextBox txt_MQTT_user_7020;
        private System.Windows.Forms.Button btn_MQTT_genID_7020;
        private System.Windows.Forms.TextBox txt_MQTT_KeepAlive_7020;
        private System.Windows.Forms.Label label34;
        private System.Windows.Forms.TextBox txt_MQTT_deviceID_7020;
        private System.Windows.Forms.Label label40;
        private System.Windows.Forms.GroupBox groupBox9;
        private System.Windows.Forms.Label label41;
        private System.Windows.Forms.CheckBox checked_Pub_Retained_7020;
        private System.Windows.Forms.Label label42;
        private System.Windows.Forms.ComboBox cb_Pub_QoS_7020;
        private System.Windows.Forms.Label label43;
        private System.Windows.Forms.RichTextBox txt_MQTT_pubMsg_7020;
        private System.Windows.Forms.Button button4;
        private System.Windows.Forms.Label label44;
        private System.Windows.Forms.TextBox txt_MQTT_PubTopic_7020;
        private System.Windows.Forms.Button btn_MQTTSub_7020;
        private System.Windows.Forms.Label label45;
        private System.Windows.Forms.TextBox txt_MQTT_SubTopic_7020;
        private System.Windows.Forms.Label label27;
        private System.Windows.Forms.CheckBox checked_MQTT_cleansession_7020;
        private System.Windows.Forms.Button btn_simimei;
        private System.Windows.Forms.Button btn_read_band;
        private System.Windows.Forms.Button btn_usbesim;
        private System.Windows.Forms.Button btn_reload;
        private System.Windows.Forms.GroupBox groupBox10;
        private System.Windows.Forms.GroupBox groupBox11;
        private System.Windows.Forms.Button qt_gps_on;
        private System.Windows.Forms.Button qt_enable_agps;
        private System.Windows.Forms.Button qt_gps_rmc;
        private System.Windows.Forms.Button qt_gps_loc;
        private System.Windows.Forms.Button quectel_btn_rst;
        private System.Windows.Forms.GroupBox groupBox12;
        private System.Windows.Forms.Button lynq_gps_on;
        private System.Windows.Forms.Button lynq_start_gps;
        private System.Windows.Forms.Button lynq_rst;
        private System.Windows.Forms.Button lynq_lbs;
        private System.Windows.Forms.Button button6;
        private System.Windows.Forms.Button lynq_gps_off;
    }
}

