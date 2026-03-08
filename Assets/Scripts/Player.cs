using UnityEngine;

[RequireComponent(typeof(CharacterController))]
public class Player : MonoBehaviour
{
    private CharacterController character;
    private Vector3 direction;
    
    // jump parameters
    public float jumpForce = 8f;
    public float gravity = 9.81f * 2f;
    
    // Arduino connector reference
    private ArduinoConnector arduinoConnector;
    
    private void Awake()
    {
        character = GetComponent<CharacterController>();
        
        // find ArduinoConnector
        arduinoConnector = FindObjectOfType<ArduinoConnector>();
        if (arduinoConnector == null)
        {
            Debug.LogWarning("ArduinoConnector not found, using keyboard control");
        }
    }

    private void OnEnable()
    {
        direction = Vector3.zero;
    }

    private void Update()
    {
        // apply gravity
        direction += gravity * Time.deltaTime * Vector3.down;

        if (character.isGrounded)
        {
            direction = Vector3.down;
            
            bool shouldJump = false;
            
            // prioritize Arduino signal, fallback to keyboard if not available
            if (arduinoConnector != null)
            {
                shouldJump = arduinoConnector.JumpSignal;
                Debug.Log($"Arduino signal detected: {shouldJump}");
            }
            else
            {
                // fallback: keyboard control
                shouldJump = Input.GetButton("Jump");
            }
            
            if (shouldJump)
            {
                direction = Vector3.up * jumpForce;
                Debug.Log($"Jump! Force: {direction.y}");
            }
        }

        character.Move(direction * Time.deltaTime);
    }

    private void OnTriggerEnter(Collider other)
    {
        if (other.CompareTag("Obstacle")) 
        {
            GameManager.Instance.GameOver();
        }
    }
}