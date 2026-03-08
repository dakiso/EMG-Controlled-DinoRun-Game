using System.Collections;
using System.Collections.Generic;
using UnityEngine;
using System.IO.Ports;

#if UNITY_EDITOR
using UnityEditor;
#endif

public class ArduinoConnector : MonoBehaviour
{
    [SerializeField] public string PortName = "COM3";  // シリアルポート名
    [SerializeField] public float BaseLineCali = 0;     // ボーレ
    private SerialPort serial;
    
    // jump signal parameters
    public float jumpThreshold = 100f;      // threshold to trigger jump
    public float cooldownTime = 0.5f;       // jump cooldown time
    public float deadZone = 50f;           // dead zone range to avoid minor fluctuations
    
    private float lastSignalValue = 0f;
    private float lastJumpTime = 0f;
    private bool isJumpSignal = false;
    
    // Signal smoothing parameters
    private Queue<float> signalBuffer = new Queue<float>();
    public int bufferSize = 5;              // smoothing window size
    
    // Flag to track if the application is quitting
    private bool isQuitting = false;
    private bool isActive = false;
    
    // Public property for other scripts to access
    public bool JumpSignal 
    { 
        get 
        { 
            bool signal = isJumpSignal; 
            isJumpSignal = false;  // reset after reading
            return signal; 
        } 
    }

    private float arduinoSignalMagnitude = 0f;
    public float ArduinoSignalMagnitude
    { 
        get 
        { 
            float magnitude = arduinoSignalMagnitude; 
            arduinoSignalMagnitude = 0f;  // reset after reading
            return magnitude; 
        } 
    }
    
    
    public float RawSignalValue { get; private set; }
    public float SmoothedSignalValue { get; private set; }
    
    #if UNITY_EDITOR
    [InitializeOnLoadMethod]
    static void InitializeOnLoad()
    {
        EditorApplication.playModeStateChanged += OnPlayModeStateChanged;
    }
    
    static void OnPlayModeStateChanged(PlayModeStateChange state)
    {
        if (state == PlayModeStateChange.ExitingPlayMode)
        {
            var connectors = FindObjectsOfType<ArduinoConnector>();
            foreach (var connector in connectors)
            {
                connector.CloseSerialPortImmediate();
            }
        }
    }
    #endif
    
    void Start()
    {
        isActive = true;
        try
        {
            serial = new SerialPort(PortName, 115200);
            serial.Open();
            serial.ReadTimeout = 100;
            Debug.Log("Port opened: " + PortName);
            
            // Initialize signal buffer with zeros
            for (int i = 0; i < bufferSize; i++)
            {
                signalBuffer.Enqueue(0f);
            }
        }
        catch (System.Exception e)
        {
            Debug.LogError("Failed to open port: " + e.Message);
            serial = null;
        }
    }

    void Update()
    {
        if (!isActive || serial == null || !serial.IsOpen)
            return;
            
        try
        {
            string data = serial.ReadLine();
            if (!string.IsNullOrEmpty(data))
            {
                int value = int.Parse(data.Trim());
                RawSignalValue = value;
                
                // Add new value to buffer
                signalBuffer.Enqueue(value);
                if (signalBuffer.Count > bufferSize)
                {
                    signalBuffer.Dequeue();
                }
                
                // Calculate smoothed value
                float sum = 0;
                foreach (float val in signalBuffer)
                {
                    sum += val;
                }
                SmoothedSignalValue = sum / signalBuffer.Count;
                SmoothedSignalValue -= BaseLineCali;  // Apply baseline calibration
                
                // Detect jump signal
                DetectJumpSignal(SmoothedSignalValue);
                
                Debug.Log($"Signal value: {value}, Smoothed value: {SmoothedSignalValue:F1}");
            }
        }
        catch (System.TimeoutException)
        {
            // Ignore timeout
        }
        catch (System.FormatException e)
        {
            Debug.LogWarning("data format error: " + e.Message);
        }
        catch (System.Exception e)
        {
            Debug.LogError("port read error: " + e.Message);
            CloseSerialPort();
        }
    }
    
    private void DetectJumpSignal(float currentValue)
    {
        float delta = Mathf.Abs(currentValue - lastSignalValue);
        
        // Check if jump conditions are met
        if (currentValue > jumpThreshold && 
            delta > deadZone && 
            Time.time - lastJumpTime > cooldownTime)
        {
            isJumpSignal = true;
            lastJumpTime = Time.time;
            arduinoSignalMagnitude = currentValue;
        }
        
        lastSignalValue = currentValue;
    }
    
    public void CloseSerialPortImmediate()
    {
        isActive = false;
        
        if (serial != null)
        {
            try
            {
                if (serial.IsOpen)
                {
                    serial.DtrEnable = false;
                    serial.RtsEnable = false;
                    serial.Close();
                    Debug.Log("Port closed immediately: " + PortName);
                }
                serial.Dispose();
            }
            catch
            {
                // Ignore
            }
            finally
            {
                serial = null;
            }
        }
    }

    private void CloseSerialPort()
    {
        isActive = false;
        
        if (serial != null)
        {
            try
            {
                if (serial.IsOpen)
                {
                    serial.DtrEnable = false;
                    serial.RtsEnable = false;
                    serial.Close();
                    Debug.Log("Port closed: " + PortName);
                }
                serial.Dispose();
            }
            catch (System.Exception e)
            {
                Debug.LogWarning("Error closing port: " + e.Message);
            }
            finally
            {
                serial = null;
            }
        }
    }
}