set(kdeconnect_webcam_SRCS
   webcamplugin.cpp
)

kdeconnect_add_plugin(kdeconnect_webcam SOURCES ${kdeconnect_webcam_SRCS})

target_link_libraries(kdeconnect_webcam
    Qt::DBus
    kdeconnectcore
    kdeconnectinterfaces
    PkgConfig::LIBAV
    KF6::Notifications
    KF6PulseAudioQt
    KF6::I18n
)
