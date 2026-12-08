macx {
    QMAKE_APPLE_DEVICE_ARCHS = x86_64
    # AGL отсутствует в новых SDK macOS. Приложение не использует его API.
    # Это меняет только параметры линковки, а не версию библиотек Qt.
    QMAKE_LIBS_OPENGL = -framework OpenGL
}
