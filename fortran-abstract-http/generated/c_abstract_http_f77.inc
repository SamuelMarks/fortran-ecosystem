C> @file c_abstract_http_f77.inc
C> @brief Auto-generated ANSI X3.9-1978 FORTRAN 77 PARAMETER constants
C> for c-abstract-http (strict 72-column fixed-form, <= 6-char names).
C     ==================================================================
C> @brief Operation succeeded (C_ABSTRACT_HTTP_SUCCESS)
      INTEGER CAHOK
C> @brief Invalid argument (C_ABSTRACT_HTTP_ERR_INVAL)
      INTEGER CAHINV
C> @brief Out of memory (C_ABSTRACT_HTTP_ERR_NOMEM)
      INTEGER CAHNOM
C> @brief Network or I/O error (C_ABSTRACT_HTTP_ERR_IO)
      INTEGER CAHIO
C> @brief Operation not supported (C_ABSTRACT_HTTP_ERR_NOTSUP)
      INTEGER CAHNSP
C> @brief Operation timed out (C_ABSTRACT_HTTP_ERR_TIMEOUT)
      INTEGER CAHTMO
C> @brief System call failed (C_ABSTRACT_HTTP_ERR_SYSCALL)
      INTEGER CAHSYS
      PARAMETER (CAHOK  = 0)
      PARAMETER (CAHINV = -1)
      PARAMETER (CAHNOM = -2)
      PARAMETER (CAHIO  = -3)
      PARAMETER (CAHNSP = -4)
      PARAMETER (CAHTMO = -5)
      PARAMETER (CAHSYS = -6)
C> @brief WebSocket framing error (C_ABSTRACT_HTTP_ERR_WS_FRAMING)
      INTEGER CAHWSF
C> @brief WebSocket handshake error (C_ABSTRACT_HTTP_ERR_WS_HANDSHAKE)
      INTEGER CAHWSH
C> @brief SSE stream parse error (C_ABSTRACT_HTTP_ERR_SSE_PARSE)
      INTEGER CAHSSE
C> @brief SSE buffer OOM (C_ABSTRACT_HTTP_ERR_SSE_OOM)
      INTEGER CAHSSO
C> @brief WebSocket closed (C_ABSTRACT_HTTP_ERR_WS_CLOSED)
      INTEGER CAHWSC
C> @brief Connection refused (C_ABSTRACT_HTTP_ERR_CONNREFUSED)
      INTEGER CAHCNF
C> @brief Transfer canceled (C_ABSTRACT_HTTP_ERR_CANCELED)
      INTEGER CAHCAN
      PARAMETER (CAHWSF = -1001)
      PARAMETER (CAHWSH = -1002)
      PARAMETER (CAHSSE = -1003)
      PARAMETER (CAHSSO = -1004)
      PARAMETER (CAHWSC = -1005)
      PARAMETER (CAHCNF = 111)
      PARAMETER (CAHCAN = 22)
C> @brief HTTP GET method (HTTP_GET)
      INTEGER CAHGET
C> @brief HTTP POST method (HTTP_POST)
      INTEGER CAHPST
C> @brief HTTP PUT method (HTTP_PUT)
      INTEGER CAHPUT
C> @brief HTTP DELETE method (HTTP_DELETE)
      INTEGER CAHDEL
C> @brief HTTP PATCH method (HTTP_PATCH)
      INTEGER CAHPAT
C> @brief HTTP HEAD method (HTTP_HEAD)
      INTEGER CAHHED
C> @brief HTTP OPTIONS method (HTTP_OPTIONS)
      INTEGER CAHOPT
      PARAMETER (CAHGET = 0)
      PARAMETER (CAHPST = 1)
      PARAMETER (CAHPUT = 2)
      PARAMETER (CAHDEL = 3)
      PARAMETER (CAHPAT = 4)
      PARAMETER (CAHHED = 5)
      PARAMETER (CAHOPT = 6)
