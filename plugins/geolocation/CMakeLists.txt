if(NOT WIN32)
   set(kdeconnect_geolocation_SRCS
        geolocationplugin.cpp
        socketworker.cpp
   )
endif()

kdeconnect_add_plugin(kdeconnect_geolocation SOURCES  ${kdeconnect_geolocation_SRCS})

if(NOT WIN32)
   target_link_libraries(kdeconnect_geolocation Qt::DBus kdeconnectcore kdeconnectinterfaces KF6::I18n)
endif()
