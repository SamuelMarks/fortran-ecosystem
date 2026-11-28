!> @file c_abstract_http_bind_mod_test.f90
!> @brief Auto-generated Fortran ISO_C_BINDING C_SIZEOF ABI tests for c_abstract_http_bind_mod.
PROGRAM c_abstract_http_bind_mod_test_f90
  USE, INTRINSIC :: ISO_C_BINDING
  USE c_abstract_http_bind_mod
  IMPLICIT NONE
  TYPE(abstracthttpactor) :: v_1
  TYPE(abstracthttpmessage) :: v_2
  TYPE(abstracthttpmessagebus) :: v_5
  TYPE(abstracthttpactorhooks) :: v_7
  TYPE(abstracthttptlskey) :: v_16
  TYPE(cmpappconfig) :: v_22
  TYPE(cmpprogressbinding) :: v_23
  TYPE(httpcookie) :: v_28
  TYPE(httpcookiejar) :: v_29
  TYPE(httpconfig) :: v_30
  TYPE(httpheader) :: v_34
  TYPE(httpheaders) :: v_35
  TYPE(httppart) :: v_36
  TYPE(httpparts) :: v_37
  TYPE(httprequest) :: v_41
  TYPE(abstracthttpcoroutine) :: v_43
  TYPE(abstracthttpcoroutinehooks) :: v_45
  TYPE(modalityeventloop) :: v_54
  TYPE(httploophooks) :: v_57
  TYPE(httptransportcontext) :: v_77
  TYPE(httpresponse) :: v_82
  TYPE(httpmultirequest) :: v_84
  TYPE(httpfuture) :: v_85
  TYPE(httprawtlshooks) :: v_150
  TYPE(c_abstract_http_sse_event) :: v_160
  TYPE(c_abstract_http_sse_config) :: v_161
  TYPE(abstracthttpthreadpool) :: v_168
  TYPE(httpclient) :: v_169
  TYPE(modalitycontext) :: v_173
  TYPE(c_abstract_http_ws_event) :: v_267
  TYPE(c_abstract_http_ws_config) :: v_268
  TYPE(abstracthttpipcpipe) :: v_298
  TYPE(abstracthttpprocess) :: v_299
  TYPE(abstracthttpprocesshooks) :: v_300
  TYPE(abstracthttpthreadpoolhooks) :: v_313
  TYPE(abstracthttpmutex) :: v_314
  TYPE(abstracthttpcond) :: v_315
  IF (SIZE(TRANSFER(v_1, (/ 0_C_INT8_T /)), KIND=C_SIZE_T) <= 0_C_SIZE_T) STOP 1
  IF (SIZE(TRANSFER(v_2, (/ 0_C_INT8_T /)), KIND=C_SIZE_T) <= 0_C_SIZE_T) STOP 1
  IF (SIZE(TRANSFER(v_5, (/ 0_C_INT8_T /)), KIND=C_SIZE_T) <= 0_C_SIZE_T) STOP 1
  IF (SIZE(TRANSFER(v_7, (/ 0_C_INT8_T /)), KIND=C_SIZE_T) <= 0_C_SIZE_T) STOP 1
  IF (SIZE(TRANSFER(v_16, (/ 0_C_INT8_T /)), KIND=C_SIZE_T) <= 0_C_SIZE_T) STOP 1
  IF (SIZE(TRANSFER(v_22, (/ 0_C_INT8_T /)), KIND=C_SIZE_T) <= 0_C_SIZE_T) STOP 1
  IF (SIZE(TRANSFER(v_23, (/ 0_C_INT8_T /)), KIND=C_SIZE_T) <= 0_C_SIZE_T) STOP 1
  IF (SIZE(TRANSFER(v_28, (/ 0_C_INT8_T /)), KIND=C_SIZE_T) <= 0_C_SIZE_T) STOP 1
  IF (SIZE(TRANSFER(v_29, (/ 0_C_INT8_T /)), KIND=C_SIZE_T) <= 0_C_SIZE_T) STOP 1
  IF (SIZE(TRANSFER(v_30, (/ 0_C_INT8_T /)), KIND=C_SIZE_T) <= 0_C_SIZE_T) STOP 1
  IF (SIZE(TRANSFER(v_34, (/ 0_C_INT8_T /)), KIND=C_SIZE_T) <= 0_C_SIZE_T) STOP 1
  IF (SIZE(TRANSFER(v_35, (/ 0_C_INT8_T /)), KIND=C_SIZE_T) <= 0_C_SIZE_T) STOP 1
  IF (SIZE(TRANSFER(v_36, (/ 0_C_INT8_T /)), KIND=C_SIZE_T) <= 0_C_SIZE_T) STOP 1
  IF (SIZE(TRANSFER(v_37, (/ 0_C_INT8_T /)), KIND=C_SIZE_T) <= 0_C_SIZE_T) STOP 1
  IF (SIZE(TRANSFER(v_41, (/ 0_C_INT8_T /)), KIND=C_SIZE_T) <= 0_C_SIZE_T) STOP 1
  IF (SIZE(TRANSFER(v_43, (/ 0_C_INT8_T /)), KIND=C_SIZE_T) <= 0_C_SIZE_T) STOP 1
  IF (SIZE(TRANSFER(v_45, (/ 0_C_INT8_T /)), KIND=C_SIZE_T) <= 0_C_SIZE_T) STOP 1
  IF (SIZE(TRANSFER(v_54, (/ 0_C_INT8_T /)), KIND=C_SIZE_T) <= 0_C_SIZE_T) STOP 1
  IF (SIZE(TRANSFER(v_57, (/ 0_C_INT8_T /)), KIND=C_SIZE_T) <= 0_C_SIZE_T) STOP 1
  IF (SIZE(TRANSFER(v_77, (/ 0_C_INT8_T /)), KIND=C_SIZE_T) <= 0_C_SIZE_T) STOP 1
  IF (SIZE(TRANSFER(v_82, (/ 0_C_INT8_T /)), KIND=C_SIZE_T) <= 0_C_SIZE_T) STOP 1
  IF (SIZE(TRANSFER(v_84, (/ 0_C_INT8_T /)), KIND=C_SIZE_T) <= 0_C_SIZE_T) STOP 1
  IF (SIZE(TRANSFER(v_85, (/ 0_C_INT8_T /)), KIND=C_SIZE_T) <= 0_C_SIZE_T) STOP 1
  IF (SIZE(TRANSFER(v_150, (/ 0_C_INT8_T /)), KIND=C_SIZE_T) <= 0_C_SIZE_T) STOP 1
  IF (SIZE(TRANSFER(v_160, (/ 0_C_INT8_T /)), KIND=C_SIZE_T) <= 0_C_SIZE_T) STOP 1
  IF (SIZE(TRANSFER(v_161, (/ 0_C_INT8_T /)), KIND=C_SIZE_T) <= 0_C_SIZE_T) STOP 1
  IF (SIZE(TRANSFER(v_168, (/ 0_C_INT8_T /)), KIND=C_SIZE_T) <= 0_C_SIZE_T) STOP 1
  IF (SIZE(TRANSFER(v_169, (/ 0_C_INT8_T /)), KIND=C_SIZE_T) <= 0_C_SIZE_T) STOP 1
  IF (SIZE(TRANSFER(v_173, (/ 0_C_INT8_T /)), KIND=C_SIZE_T) <= 0_C_SIZE_T) STOP 1
  IF (SIZE(TRANSFER(v_267, (/ 0_C_INT8_T /)), KIND=C_SIZE_T) <= 0_C_SIZE_T) STOP 1
  IF (SIZE(TRANSFER(v_268, (/ 0_C_INT8_T /)), KIND=C_SIZE_T) <= 0_C_SIZE_T) STOP 1
  IF (SIZE(TRANSFER(v_298, (/ 0_C_INT8_T /)), KIND=C_SIZE_T) <= 0_C_SIZE_T) STOP 1
  IF (SIZE(TRANSFER(v_299, (/ 0_C_INT8_T /)), KIND=C_SIZE_T) <= 0_C_SIZE_T) STOP 1
  IF (SIZE(TRANSFER(v_300, (/ 0_C_INT8_T /)), KIND=C_SIZE_T) <= 0_C_SIZE_T) STOP 1
  IF (SIZE(TRANSFER(v_313, (/ 0_C_INT8_T /)), KIND=C_SIZE_T) <= 0_C_SIZE_T) STOP 1
  IF (SIZE(TRANSFER(v_314, (/ 0_C_INT8_T /)), KIND=C_SIZE_T) <= 0_C_SIZE_T) STOP 1
  IF (SIZE(TRANSFER(v_315, (/ 0_C_INT8_T /)), KIND=C_SIZE_T) <= 0_C_SIZE_T) STOP 1
END PROGRAM c_abstract_http_bind_mod_test_f90
