#!/bin/bash

echo "╔════════════════════════════════════════════╗"
echo "║    RECONECTAR EV3 DESPUÉS DE REINICIO      ║"
echo "╚════════════════════════════════════════════╝"
echo ""

# Paso 1: Detectar la IP del EV3
echo "🔍 Paso 1: Detectando IP del EV3 en interfaz usb1..."
EV3_IP=$(ip addr show usb1 | grep "inet.*scope link" | awk '{print $2}' | cut -d'/' -f1)

if [ -z "$EV3_IP" ]; then
    echo "❌ No se detectó IP en usb1. Asegúrate de que el EV3 esté encendido y conectado."
    exit 1
fi

echo "✓ IP detectada del EV3: $EV3_IP"

# Paso 2: Configurar la interfaz del Jetson
JETSON_IP="${EV3_IP%.*}.1"  # Cambiar último octeto a .1
echo ""
echo "🔧 Paso 2: Configurando interfaz Jetson con IP: $JETSON_IP/16"
sudo ip addr add $JETSON_IP/16 dev usb1 2>/dev/null

if [ $? -eq 0 ]; then
    echo "✓ Interfaz configurada correctamente"
else
    echo "⚠️  Interfaz ya estaba configurada (esto es normal)"
fi

# Paso 3: Verificar conexión SSH
echo ""
echo "🔐 Paso 3: Verificando conexión SSH..."
ssh -i ~/.ssh/id_rsa_ev3 -o ConnectTimeout=5 -o BatchMode=yes robot@$EV3_IP 'echo "SSH OK"' 2>/dev/null

if [ $? -eq 0 ]; then
    echo "✓ Conexión SSH exitosa"
else
    echo "❌ Error: No se pudo conectar por SSH"
    echo "   Verifica que la clave SSH esté configurada:"
    echo "   ssh-copy-id -i ~/.ssh/id_rsa_ev3.pub robot@$EV3_IP"
    exit 1
fi

# Mostrar comandos listos para usar
echo ""
echo "════════════════════════════════════════════"
echo "✅ EV3 LISTO PARA USAR"
echo "════════════════════════════════════════════"
echo ""
echo "📝 IP del EV3: $EV3_IP"
echo ""
echo "🧪 Para verificar sensores:"
echo "   cd build && ./verify_sensors $EV3_IP"
echo ""
echo "🤖 Para entrenar el robot:"
echo "   cd build && ./train_navigator $EV3_IP"
echo ""
echo "🔧 Para probar movimiento:"
echo "   cd build && ./test_wheel_movement $EV3_IP"
echo ""
echo "════════════════════════════════════════════"
