# Compatibilidad y límites conocidos

- XboxFive es una interfaz/integración sobre xemu para PS4, no un emulador de Xbox Series S.
- El motor emula la Xbox original. El port PS4 tiene limitaciones de CPU Jaguar, traducción de instrucciones, sincronización CPU/GPU y compatibilidad por juego.
- El usuario probó The Simpsons: Road Rage y reportó que no va fluido.
- La documentación del port base identificaba Crash Bandicoot: The Wrath of Cortex y Halo 2 como los dos títulos probados en la versión documentada, ambos lentos. Eso no es una certificación de rendimiento de cada PKG XboxFive.
- El AOT puede registrar código ejecutado y traducirlo en un PC para ese título. No garantiza una tasa de FPS concreta y los artefactos AOT deben corresponder al mismo juego y versión del emulador.
- El selector HDD solo valida existencia/archivo/tamaño no vacío; no verifica por completo la integridad del QCOW2.
- Pasar el filtro por tamaño de BIOS no sustituye la comprobación de compatibilidad MCPX/Flash BIOS que Xemu realiza.

No anuncies “todos los juegos compatibles”, 60 FPS ni compatibilidad completa sin pruebas reproducibles por título.
