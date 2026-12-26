# Troubleshooting Guide

## Receiver does not appear on iPhone
- Ensure your Windows PC and iPhone are on the same local Wi-Fi/LAN subnet.
- Allow `NOVARIX.Mirror.exe` through Windows Defender Firewall for Private networks.
- On the Dashboard, select the active network interface and click **Start receiver**.

## Engine fails to load
- Ensure `novarix_engine.dll` is in the same directory as `NOVARIX.Mirror.exe`.
- Check `%LOCALAPPDATA%\NOVARIX\Mirror\engine.log` for details.

## OBS Studio does not show the mirror window
- Click **Open mirror window** on the Dashboard so `NOVARIX Mirror - iPhone` is open.
- In OBS, use **Window Capture** and select `[NOVARIX.Mirror.exe]: NOVARIX Mirror - iPhone`.
