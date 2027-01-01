add_custom_target(HyperionDomainRunTests ALL
  COMMAND ${CMAKE_CTEST_COMMAND} --output-on-failure -C $<CONFIG>
  WORKING_DIRECTORY ${CMAKE_BINARY_DIR}
  DEPENDS ${HYPERION_DOMAIN_TEST_TARGETS}
  COMMENT "Running HyperionDomain unit tests"
  VERBATIM
)
