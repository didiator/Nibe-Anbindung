#!/usr/bin/env python3
"""
ArduinoOTA Upload Script for SAMD21 (MKR Zero)
Uploads firmware to 192.168.2.4:65280 using HTTP POST
"""

import socket
import sys
import os
import hashlib
import base64

# Configuration
TARGET_IP = "192.168.2.4"
TARGET_PORT = 65280
PASSWORD = "dgl150582"
FIRMWARE_PATH = ".pio/build/mkrzero/firmware.bin"

def calculate_md5(filename):
    """Calculate MD5 hash of file"""
    hash_md5 = hashlib.md5()
    with open(filename, "rb") as f:
        for chunk in iter(lambda: f.read(4096), b""):
            hash_md5.update(chunk)
    return hash_md5.hexdigest()

def upload_firmware():
    """Upload firmware via ArduinoOTA HTTP protocol"""
    
    # Check if firmware exists
    if not os.path.exists(FIRMWARE_PATH):
        print(f"ERROR: Firmware not found: {FIRMWARE_PATH}")
        return False
    
    # Get firmware size
    firmware_size = os.path.getsize(FIRMWARE_PATH)
    print(f"Firmware: {FIRMWARE_PATH}")
    print(f"Size: {firmware_size} bytes")
    
    # Calculate MD5
    md5_hash = calculate_md5(FIRMWARE_PATH)
    print(f"MD5: {md5_hash}")
    
    # Create Basic Auth header
    credentials = f"arduino:{PASSWORD}"
    auth_bytes = credentials.encode('utf-8')
    auth_b64 = base64.b64encode(auth_bytes).decode('utf-8')
    
    try:
        # Connect to device
        print(f"\nConnecting to {TARGET_IP}:{TARGET_PORT}...")
        sock = socket.socket(socket.AF_INET, socket.SOCK_STREAM)
        sock.settimeout(30)  # Longer timeout for upload
        sock.connect((TARGET_IP, TARGET_PORT))
        print("Connected!")
        
        # Build HTTP POST request
        print("\nSending HTTP POST request...")
        request = (
            f"POST /sketch HTTP/1.1\r\n"
            f"Host: {TARGET_IP}\r\n"
            f"Authorization: Basic {auth_b64}\r\n"
            f"Content-Length: {firmware_size}\r\n"
            f"Content-Type: application/octet-stream\r\n"
            f"\r\n"
        )
        
        # Send HTTP headers
        sock.sendall(request.encode('utf-8'))
        
        # Send firmware data
        print(f"Uploading firmware ({firmware_size} bytes)...")
        with open(FIRMWARE_PATH, 'rb') as f:
            bytes_sent = 0
            while True:
                chunk = f.read(1024)
                if not chunk:
                    break
                sock.sendall(chunk)
                bytes_sent += len(chunk)
                percent = (bytes_sent * 100) // firmware_size
                print(f"\rProgress: {percent}% ({bytes_sent}/{firmware_size} bytes)", end='', flush=True)
        
        print("\n\nWaiting for device response...")
        
        # Read response
        response = b''
        sock.settimeout(5)
        try:
            while True:
                data = sock.recv(1024)
                if not data:
                    break
                response += data
        except socket.timeout:
            pass
        
        sock.close()
        
        # Parse response
        response_str = response.decode('utf-8', errors='ignore')
        print(f"\nServer response:\n{response_str}")
        
        if '200 OK' in response_str:
            print("\n✓ Upload successful!")
            print("Device will reboot and apply update...")
            return True
        else:
            print(f"\n✗ Upload failed!")
            return False
            
    except socket.timeout:
        print("\n✗ Connection timeout")
        return False
    except ConnectionRefusedError:
        print(f"\n✗ Connection refused - is OTA enabled on device?")
        return False
    except Exception as e:
        print(f"\n✗ Error: {e}")
        import traceback
        traceback.print_exc()
        return False

if __name__ == "__main__":
    print("=" * 60)
    print("ArduinoOTA Upload Tool")
    print("=" * 60)
    
    success = upload_firmware()
    sys.exit(0 if success else 1)
