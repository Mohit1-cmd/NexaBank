#!/bin/bash

echo "Session Cleanup Utility"
echo "======================="
echo ""
echo " WARNING: This will clear ALL active sessions!"
echo "   All users will need to login again."
echo ""
read -p "Continue? (y/n): " confirm

if [ "$confirm" = "y" ] || [ "$confirm" = "Y" ]; then
    rm -f data/sessions.dat
    touch data/sessions.dat
    chmod 644 data/sessions.dat
    echo " All sessions cleared successfully"
    echo " Users can now login again"
else
    echo "Operation cancelled"
fi
