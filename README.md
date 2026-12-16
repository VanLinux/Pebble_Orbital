# Pebble_Orbital
Aplicación para reloj inteligente Pebble Time primera versión.

## Órbita 1.2 · Héctor Alonso Benítez García (VanLinux)
GNU GPL v3. Consulta LICENSE y la licencia independiente de ical.js.

Elige fondo blanco o negro y uno de cinco colores para la hora y la aguja. En 24 h la medianoche está arriba. En 12 h se muestra la mitad actual del día, con indicador AM/PM. Los eventos que atraviesan el mediodía se recortan al intervalo visible. Elige rayas y números, solo números, solo rayas o dial limpio para ampliar los anillos. Las filas vacías mantienen los colores de las demás y no ocupan anillos. Cada esquina se activa por separado. Arriba se muestran fecha y batería. Abajo aparecen clima y conexión a la aplicación del teléfono (BT OK o BT X).

La ubicación inicial es CDMX. Puedes escribir otra latitud y longitud. Si el clima está activo se consultan cada hora las coordenadas indicadas en [Open-Meteo](https://open-meteo.com/) sin GPS. Se resumen los códigos meteorológicos en sol, nubes o lluvia (incluye otras precipitaciones en las próximas tres horas). Tras 90 minutos sin actualización aparece --. Datos adaptados bajo [CC BY 4.0](https://creativecommons.org/licenses/by/4.0/).

Desde el directorio del proyecto ejecuta `pebble build` y después `node test.js`. El nombre del paquete generado depende del nombre de la carpeta.

# Orbita para Pebble Time
Instala el archivo .pbw desde Android con Pebble. Selecciona la esfera y abre Ajustes. Pega hasta seis URL HTTPS de suscripción ICS, una por campo. Guarda y vuelve a entrar para consultar el estado. Las URL privadas dan acceso al calendario. Se guardan localmente en el teléfono sin cifrado adicional. No las compartas. El manifiesto clásico v1 permite descargar desde dominios elegidos por el usuario.
Cada fila ocupa un anillo, desde el exterior hacia dentro. Para cambiar el color mueve el enlace a otra fila. Se muestran hasta 48 intervalos diarios con horario, sin títulos. Se omiten eventos de día completo. El teléfono debe tener la misma zona que el reloj. Usa UTC o incluye VTIMEZONE para zonas externas. Diseñado para días de 24 horas de Ciudad de México. Las series se recorren hasta 20000 instancias. Sin conexión se mantiene el día sincronizado hasta medianoche.
Compilación con SDK 4.44 desde Orbita usando pebble build. Prueba del JS compilado con node test.js. Incluye ical.js 1.5.0.
