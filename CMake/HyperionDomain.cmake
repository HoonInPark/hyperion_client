set(HYPERION_DOMAIN_TARGET_NAME HyperionDomain)

set(HYPERION_DOMAIN_PUBLIC_DIR "${CMAKE_SOURCE_DIR}/Source/HyperionDomain/Public")
set(HYPERION_DOMAIN_PRIVATE_DIR "${CMAKE_SOURCE_DIR}/Source/HyperionDomain/Private")

add_library(${HYPERION_DOMAIN_TARGET_NAME} STATIC
  "${HYPERION_DOMAIN_PRIVATE_DIR}/Core/Math.cpp"
  "${HYPERION_DOMAIN_PRIVATE_DIR}/AntiGravity/StandardAntiGravityPolicy.cpp"
  "${HYPERION_DOMAIN_PRIVATE_DIR}/Gravity/StandardGravityPolicy.cpp"
  "${HYPERION_DOMAIN_PRIVATE_DIR}/Thruster/StandardThrusterPolicy.cpp"
  "${HYPERION_DOMAIN_PRIVATE_DIR}/Locomotion/StandardLocomotionModePolicy.cpp"
  "${HYPERION_DOMAIN_PRIVATE_DIR}/Faction/StandardFactionCombatPolicy.cpp"
  "${HYPERION_DOMAIN_PRIVATE_DIR}/Capture/StandardCapturePolicy.cpp"
  "${HYPERION_DOMAIN_PRIVATE_DIR}/LaserSniper/StandardLaserSniperPolicy.cpp"
  "${HYPERION_DOMAIN_PRIVATE_DIR}/Replication/NullMovementPredictor.cpp"
  "${HYPERION_DOMAIN_PRIVATE_DIR}/Replication/SnapshotBuffer.cpp"
  "${HYPERION_DOMAIN_PRIVATE_DIR}/Replication/PendingCommandTracker.cpp"
  "${HYPERION_DOMAIN_PRIVATE_DIR}/Session/ClientDomainSession.cpp"
)

add_library(hyperion::domain ALIAS ${HYPERION_DOMAIN_TARGET_NAME})

target_include_directories(${HYPERION_DOMAIN_TARGET_NAME}
  PUBLIC
    "${HYPERION_DOMAIN_PUBLIC_DIR}"
  PRIVATE
    "${HYPERION_DOMAIN_PRIVATE_DIR}"
)

if(MSVC)
  target_compile_options(${HYPERION_DOMAIN_TARGET_NAME} PRIVATE /W4 /WX)
else()
  target_compile_options(${HYPERION_DOMAIN_TARGET_NAME} PRIVATE -Wall -Wextra -Wpedantic -Werror)
endif()
