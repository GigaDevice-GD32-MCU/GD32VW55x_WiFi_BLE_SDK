/*!
    \file    mqtt_ssl_config.c
    \brief   MQTT ssl shell config for GD32VW55x WiFi SDK

    \version 2023-10-27, V1.0.0, firmware for GD32VW55x
*/

/*
    Copyright (c) 2026, GigaDevice Semiconductor Inc.

    Redistribution and use in source and binary forms, with or without modification,
are permitted provided that the following conditions are met:

    1. Redistributions of source code must retain the above copyright notice, this
       list of conditions and the following disclaimer.
    2. Redistributions in binary form must reproduce the above copyright notice,
       this list of conditions and the following disclaimer in the documentation
       and/or other materials provided with the distribution.
    3. Neither the name of the copyright holder nor the names of its contributors
       may be used to endorse or promote products derived from this software without
       specific prior written permission.

    THIS SOFTWARE IS PROVIDED BY THE COPYRIGHT HOLDERS AND CONTRIBUTORS "AS IS"
AND ANY EXPRESS OR IMPLIED WARRANTIES, INCLUDING, BUT NOT LIMITED TO, THE IMPLIED
WARRANTIES OF MERCHANTABILITY AND FITNESS FOR A PARTICULAR PURPOSE ARE DISCLAIMED.
IN NO EVENT SHALL THE COPYRIGHT HOLDER OR CONTRIBUTORS BE LIABLE FOR ANY DIRECT,
INDIRECT, INCIDENTAL, SPECIAL, EXEMPLARY, OR CONSEQUENTIAL DAMAGES (INCLUDING, BUT
NOT LIMITED TO, PROCUREMENT OF SUBSTITUTE GOODS OR SERVICES; LOSS OF USE, DATA, OR
PROFITS; OR BUSINESS INTERRUPTION) HOWEVER CAUSED AND ON ANY THEORY OF LIABILITY,
WHETHER IN CONTRACT, STRICT LIABILITY, OR TORT (INCLUDING NEGLIGENCE OR OTHERWISE)
ARISING IN ANY WAY OUT OF THE USE OF THIS SOFTWARE, EVEN IF ADVISED OF THE POSSIBILITY
OF SUCH DAMAGE.
*/
#include "app_cfg.h"

const char mqtt_baidu_ca[] =
"-----BEGIN CERTIFICATE-----\r\n" \
"MIIDXzCCAkegAwIBAgILBAAAAAABIVhTCKIwDQYJKoZIhvcNAQELBQAwTDEgMB4G\r\n" \
"A1UECxMXR2xvYmFsU2lnbiBSb290IENBIC0gUjMxEzARBgNVBAoTCkdsb2JhbFNp\r\n" \
"Z24xEzARBgNVBAMTCkdsb2JhbFNpZ24wHhcNMDkwMzE4MTAwMDAwWhcNMjkwMzE4\r\n" \
"MTAwMDAwWjBMMSAwHgYDVQQLExdHbG9iYWxTaWduIFJvb3QgQ0EgLSBSMzETMBEG\r\n" \
"A1UEChMKR2xvYmFsU2lnbjETMBEGA1UEAxMKR2xvYmFsU2lnbjCCASIwDQYJKoZI\r\n" \
"hvcNAQEBBQADggEPADCCAQoCggEBAMwldpB5BngiFvXAg7aEyiie/QV2EcWtiHL8\r\n" \
"RgJDx7KKnQRfJMsuS+FggkbhUqsMgUdwbN1k0ev1LKMPgj0MK66X17YUhhB5uzsT\r\n" \
"gHeMCOFJ0mpiLx9e+pZo34knlTifBtc+ycsmWQ1z3rDI6SYOgxXG71uL0gRgykmm\r\n" \
"KPZpO/bLyCiR5Z2KYVc3rHQU3HTgOu5yLy6c+9C7v/U9AOEGM+iCK65TpjoWc4zd\r\n" \
"QQ4gOsC0p6Hpsk+QLjJg6VfLuQSSaGjlOCZgdbKfd/+RFO+uIEn8rUAVSNECMWEZ\r\n" \
"XriX7613t2Saer9fwRPvm2L7DWzgVGkWqQPabumDk3F2xmmFghcCAwEAAaNCMEAw\r\n" \
"DgYDVR0PAQH/BAQDAgEGMA8GA1UdEwEB/wQFMAMBAf8wHQYDVR0OBBYEFI/wS3+o\r\n" \
"LkUkrk1Q+mOai97i3Ru8MA0GCSqGSIb3DQEBCwUAA4IBAQBLQNvAUKr+yAzv95ZU\r\n" \
"RUm7lgAJQayzE4aGKAczymvmdLm6AC2upArT9fHxD4q/c2dKg8dEe3jgr25sbwMp\r\n" \
"jjM5RcOO5LlXbKr8EpbsU8Yt5CRsuZRj+9xTaGdWPoO4zzUhw8lo/s7awlOqzJCK\r\n" \
"6fBdRoyV3XpYKBovHd7NADdBj+1EbddTKJd+82cEHhXXipa0095MJ6RMG3NzdvQX\r\n" \
"mcIfeg7jLQitChws/zyrVQ4PkX4268NXSb7hLi18YIvDQVETI53O9zJrlAGomecs\r\n" \
"Mx86OyXShkDOOyyGeMlhLxS67ttVb9+E7gUJTb0o2HLO02JQZR7rkpeDMdmztcpH\r\n" \
"WD9f\r\n" \
"-----END CERTIFICATE-----\r\n";
const size_t mqtt_baidu_ca_len = sizeof(mqtt_baidu_ca);

const char mqtt_baidu_client_crt[] =
"-----BEGIN CERTIFICATE-----\r\n" \
"MIIEmzCCA4OgAwIBAgIDH0WKMA0GCSqGSIb3DQEBCwUAMG4xCzAJBgNVBAYTAkNO\r\n" \
"MSMwIQYDVQQDDBpvbmxpbmUuaW90ZGV2aWNlLmJhaWR1LmNvbTEOMAwGA1UECgwF\r\n" \
"QkFJRFUxDDAKBgNVBAsMA0JDRTEcMBoGCSqGSIb3DQEJARYNaW90QGJhaWR1LmNv\r\n" \
"bTAeFw0yMzEwMjAwNTIwMDFaFw0zMzEwMTcwNTIwMDFaMEMxDjAMBgNVBAoMBUJh\r\n" \
"aWR1MQswCQYDVQQGEwJDTjEWMBQGA1UEAwwNYWZzdW16eS9mZWlnZTEMMAoGA1UE\r\n" \
"CwwDQkNFMIIBIjANBgkqhkiG9w0BAQEFAAOCAQ8AMIIBCgKCAQEAgMlgtHQqtKg5\r\n" \
"CxpumURDIADkJlcBQJWxa6XmfW+NxyDyT/BsGUiq8L/D9ptnJ7p5hyWDqhAXJSa7\r\n" \
"tGA9433RmlC43grSpxEw64EQkQ6LGLxXQ8Qk50W2ySOnR+zvH0VyB69wmUXwLa/L\r\n" \
"/wv5DPzoZhcAZV5AIPJJt3WwDwZHLMtJyY+XURFGGIuMYTs+CA5yvxEZeCWFi9Y7\r\n" \
"P87YZrgX6xlSfBp962pTNeiwdVgvvOPrNWMIjCkpxPSxbYtcJYrwaAmit1dUoNhP\r\n" \
"bS0Udyfw3dhoK9MzIabiqdECTZnsWRHyKCSJAx3sgJphgqAz9UHVYDfjRJjWswNm\r\n" \
"0dGKAwD3TwIDAQABo4IBazCCAWcwHQYDVR0OBBYEFDWqaWRg6M5WUHmPTZzZyLN4\r\n" \
"bnI7MAwGA1UdEwEB/wQCMAAwHwYDVR0jBBgwFoAUs+sTxDBPAMKn6xUOzNgrJ3YT\r\n" \
"ZFcwgaMGA1UdHwSBmzCBmDCBlaCBkqCBj4aBjGh0dHA6Ly9wa2lpb3YuYmFpZHVi\r\n" \
"Y2UuY29tL3YxL3BraS9jcmw/Y21kPWNybCZmb3JtYXQ9UEVNJmlzc3Vlcj1DPUNO\r\n" \
"LENOPW9ubGluZS5pb3RkZXZpY2UuYmFpZHUuY29tLEVNQUlMQUREUkVTUz1pb3RA\r\n" \
"YmFpZHUuY29tLE89QkFJRFUsT1U9QkNFMEIGCCsGAQUFBwEBBDYwNDAyBggrBgEF\r\n" \
"BQcwAYYmaHR0cDovL3BraWlvdi5iYWlkdWJjZS5jb20vdjEvcGtpL29jc3AwDgYD\r\n" \
"VR0PAQH/BAQDAgP4MB0GA1UdJQQWMBQGCCsGAQUFBwMCBggrBgEFBQcDBDANBgkq\r\n" \
"hkiG9w0BAQsFAAOCAQEAg4pvwaMa89SspoQbfFPZxIw1N94qxXNuF/wgCMHACmRj\r\n" \
"T4omZezVXmfxG8aSPDMPnUYpaIYqdyhWijid3jNG2c5K2RXGfvxkF6sFeb+0rOd4\r\n" \
"4XYfdF1SyZil5bIVxmWKsikb9zM4VW/hQ76b8cOZNqmBWbx+YlphwQ/FQU7tD4Hl\r\n" \
"qD2AcikbRFYv153/0c8gjFF2HKhsAZhL7LoHrB8MQkBNGy4679TiYy4id/JEIA8j\r\n" \
"N3JWqLgOO7txDQZCIO5axvbSxIUWkgv4TVhU1dxRzzFswpJHWIwICoadaJh9ceCX\r\n" \
"iYZLprcqj/WE5BRR7PvtSngBZn2VBxhth0yE4CX4aA==\r\n" \
"-----END CERTIFICATE-----\r\n";
const size_t mqtt_baidu_client_crt_len = sizeof(mqtt_baidu_client_crt);

const char mqtt_baidu_client_private_key[] =
"-----BEGIN RSA PRIVATE KEY-----\r\n" \
"MIIEowIBAAKCAQEAgMlgtHQqtKg5CxpumURDIADkJlcBQJWxa6XmfW+NxyDyT/Bs\r\n" \
"GUiq8L/D9ptnJ7p5hyWDqhAXJSa7tGA9433RmlC43grSpxEw64EQkQ6LGLxXQ8Qk\r\n" \
"50W2ySOnR+zvH0VyB69wmUXwLa/L/wv5DPzoZhcAZV5AIPJJt3WwDwZHLMtJyY+X\r\n" \
"URFGGIuMYTs+CA5yvxEZeCWFi9Y7P87YZrgX6xlSfBp962pTNeiwdVgvvOPrNWMI\r\n" \
"jCkpxPSxbYtcJYrwaAmit1dUoNhPbS0Udyfw3dhoK9MzIabiqdECTZnsWRHyKCSJ\r\n" \
"Ax3sgJphgqAz9UHVYDfjRJjWswNm0dGKAwD3TwIDAQABAoIBACAD78psZoFqoGOm\r\n" \
"OoBXe+hk0FLHpkQL8oM0RsxAAxrRketVdUoDypr20RxpHYe+z59NMCICxf4yVs9M\r\n" \
"bZY0HPsjvhFU13E40NR6zUeCOgn4KClshVAJAJuYBWnX+MnpVaObdX5k6IQzA59v\r\n" \
"toYICS334d1RRNfr4298Djxt7xuvQul4g0MVoDGnnTDyfu06WtYYonfc1qL+MZYw\r\n" \
"KV3s+Cq9X2k2TypN5+VrrG0XEqDVV84UDzw9TfimBEF699Z5YW2osOFyBX+rtrds\r\n" \
"HKcQRXL1FHWtPNOCHYQMzbyByqwAjQOJSzKomMpbVVW130DUMZaRPriiapqkuPpr\r\n" \
"m7nM/QECgYEAyg2G2tRLSWUsNKJ9rQjKkhcEm5RTQP7iLciDQAF/AH1F5/NCg/IW\r\n" \
"UL+pZ7LnaEfflAkPx1r/Yj3VIslSNWWGgbo2LC5hZZFiipSPiA0Yr9DvZSnx5M0h\r\n" \
"vsDtW9TheKCmAk5ObQhtnvJJGMMuPun6oHDt+Cm1MQ+ZkeLyaBoHgmECgYEAoywM\r\n" \
"DlQH3kqJaNUO5msp2v4aT38kUH7MYh92V5/D5pjLBd3LNh1TeOMtl/E2BByVVQuU\r\n" \
"ug20pk+PvEfXdQrLDJSmzCuD/4BTKYzVTEEguBsjWTLAxYzqcW+sH4F26MmHo5vj\r\n" \
"1MSDPv2QtScaIvJ1vimCRvdsHNqLxz6fbcBcN68CgYBYqXLhl4Kp5EFvn1Xylgb9\r\n" \
"8CfPdVjLDo2FdZVSgtWOC2qfi7lGWPa93DykCndM5S0QsqE/44hpPaTHLPxr/e72\r\n" \
"AhY/cOLARPmuwd3x331TuSUziSJiOjlykQoW3+VIn4X5QQ9c/PPNaZf1y8ABT37w\r\n" \
"5F0oJnUh4CyNPb8NO07MQQKBgHHUbYilWGPbjaZjU6Ssx6MtNv+US6oX+s7M8grI\r\n" \
"uqoolyE9i+DxbmTb3terfyo5IngUvylYHFkVEcmgOI8++02Ieh/ej5PzWpCW3cn3\r\n" \
"eTLWQ7+bJ13pIzgFVocYEvLsfEJHoxWwDXso+wVVBOeySy9g17BYNMSgNXjGmAPB\r\n" \
"eNOjAoGBAI0w1Zq/YXL/fXnvIpzPfUzewCOtEUk0DwjsKly96pEm5HM91zwH5w8L\r\n" \
"VFesuvRAkrXs+OLizwwfAAwRt2uf3Fq4tIuJeLDx2x9CxqPJQEkXmwWkSptFVyg6\r\n" \
"kJZPMWZeH1iWOlm5aVI5GwRoLaqIw/2KOhprfVRsU6uiedmWecp/\r\n" \
"-----END RSA PRIVATE KEY-----\r\n";
const size_t mqtt_baidu_client_private_key_len = sizeof(mqtt_baidu_client_private_key);


const char mqtt_mosquitto_ca[] =
"-----BEGIN CERTIFICATE-----\r\n" \
"MIIDIDCCAggCCQD13otqCNU1MTANBgkqhkiG9w0BAQsFADBSMQswCQYDVQQGEwJD\r\n" \
"TjELMAkGA1UECAwCSlMxCzAJBgNVBAcMAlNaMQswCQYDVQQKDAJHRDELMAkGA1UE\r\n" \
"CwwCR0QxDzANBgNVBAMMBlJvb3RDQTAeFw0yNjA2MDIwNjMxMTNaFw0zNjA1MzAw\r\n" \
"NjMxMTNaMFIxCzAJBgNVBAYTAkNOMQswCQYDVQQIDAJKUzELMAkGA1UEBwwCU1ox\r\n" \
"CzAJBgNVBAoMAkdEMQswCQYDVQQLDAJHRDEPMA0GA1UEAwwGUm9vdENBMIIBIjAN\r\n" \
"BgkqhkiG9w0BAQEFAAOCAQ8AMIIBCgKCAQEAraeyaMCyYlnrlZnMJMMuSqcX90c2\r\n" \
"bgEd7BBbCZ2HMHtPufjDRJx6u29ZRoMzZWRa+BKc8sMXhOMgrRz3ZZXjoa8EyHUT\r\n" \
"eOZnQ4LcgA+SSp9ciZrh6YDrPDxQF+Uf5a4yhnvZ8TFBp8AIrOZ6NnVfARFP9DoR\r\n" \
"zKEV4poPkBqu3uaVTE95x14WBQl5fW2fvImCR4H8Iz0DsUcMCiFRy8fnBPEDMwb3\r\n" \
"SZLkWRw+ClFhS1z+OiLKjnYhIhaUgpZ0Y+Z0dcks+TOlHqPYw0C5hL2nd6OM8pAG\r\n" \
"zytSMeGlAfoRhhfOuEZMFpAfi62ZY4mmFsD68e9PqhDwRVZCicWkRUAKIQIDAQAB\r\n" \
"MA0GCSqGSIb3DQEBCwUAA4IBAQATIzly6UdVII2K2KNBCjYBWPLoUQBlfKeKBdCT\r\n" \
"+VLAbe59OSH7yFr6StJfzZ3kkNNgHI4cog88868WFsNNiwkVFNSCowa3o+y2gnaA\r\n" \
"wWkXOF5FEhoH6CyXc2V2HQ/S100uEulvnROib0V4YnUmsGzEmBUtPFiFR1DK456Z\r\n" \
"fyqIB2G+StZAI4Yi4R4zxZlgXXJZtRyKjIvLSYepw0p98T+zAmEbNMMUHtWq21t0\r\n" \
"ckCwqFzHFXBttXNtRhQi3pHafzf1NL5tGJpf6r9sxGWFrjkM3lmQEn43INnmoxzE\r\n" \
"L3RAbyuutAJy2j0jeffJrqD02be3vRHfpc2rJWbeN6UOEp98\r\n" \
"-----END CERTIFICATE-----\r\n";
const size_t mqtt_mosquitto_ca_len = sizeof(mqtt_mosquitto_ca);

const char mqtt_mosquitto_client_crt[] =
"-----BEGIN CERTIFICATE-----\r\n" \
"MIIDJDCCAgwCCQDlopPCr0GQOjANBgkqhkiG9w0BAQsFADBSMQswCQYDVQQGEwJD\r\n" \
"TjELMAkGA1UECAwCSlMxCzAJBgNVBAcMAlNaMQswCQYDVQQKDAJHRDELMAkGA1UE\r\n" \
"CwwCR0QxDzANBgNVBAMMBlJvb3RDQTAeFw0yNjA2MDIwNjM5MTVaFw0zNjA1MzAw\r\n" \
"NjM5MTVaMFYxCzAJBgNVBAYTAkNOMQswCQYDVQQIDAJKUzELMAkGA1UEBwwCU1ox\r\n" \
"CzAJBgNVBAoMAkdEMQswCQYDVQQLDAJHRDETMBEGA1UEAwwKQ2xpZW50Q2VydDCC\r\n" \
"ASIwDQYJKoZIhvcNAQEBBQADggEPADCCAQoCggEBAOKJvHPXnyz1ADBzd1mzQ0vb\r\n" \
"pI+YK3s70gQu28dbykd4EvIqux+tokB7XXl/zCGBqNUrJa2M2XPHNSgZ7//Z1g2i\r\n" \
"kWcAbCeD4A1mvOYdM7DtmoPTYBPrxDK6wqmRU20ve19WT37gGBrZainvGHPJKpOD\r\n" \
"VPh3eql303m77tfYpPur+g3HSgjqmldrZhPADCj1FSYcjyc1nSZSZEaYblcM0Nf+\r\n" \
"yTmaIkLJVQQePcPnLCQ956VqOZgZLD2VO5agixE/nWs5kbz4+NQfZPqsYYRmrr7P\r\n" \
"emUbJO3kig5UtisCrAzuJ9ymFdirBXzqTHfacwtpusf4WmKvfMdf1CUhylVn1HcC\r\n" \
"AwEAATANBgkqhkiG9w0BAQsFAAOCAQEADufIHKcJiiH7+0KqlxFk8TvM05asA+p/\r\n" \
"AoUBVFIpwniU/498FH3ImRsrfrRAod8zw633+9zWv8i0iCT2y29eO+yMmuptfRnd\r\n" \
"Xv3HmKytjofUxrr6kDCrh2MePUKyh++KFR6Kf4TbkrgfWVVRaDvb9a/zBVlUl1Sd\r\n" \
"ODjXbqOMqUH1eJi1AY52RB6D3ROu4UM0HGplTPyEtiKqgrRrLEzkGLcrPU90FOyk\r\n" \
"vN0dFLpcLhcLLzENpeCveQ/nDl1F4PleujqZmmPk38NLk9sQGlib7aqg0CD6Wxxd\r\n" \
"Ka8UhPiB40EY5MXf4KalYizjKO6BVuySt+VtEGRCzQ2wuCgEAHbqIw==\r\n" \
"-----END CERTIFICATE-----\r\n";
const size_t mqtt_mosquitto_client_crt_len = sizeof(mqtt_mosquitto_client_crt);

const char mqtt_mosquitto_client_private_key[] =
"-----BEGIN RSA PRIVATE KEY-----\r\n" \
"MIIEpAIBAAKCAQEA4om8c9efLPUAMHN3WbNDS9ukj5grezvSBC7bx1vKR3gS8iq7\r\n" \
"H62iQHtdeX/MIYGo1SslrYzZc8c1KBnv/9nWDaKRZwBsJ4PgDWa85h0zsO2ag9Ng\r\n" \
"E+vEMrrCqZFTbS97X1ZPfuAYGtlqKe8Yc8kqk4NU+Hd6qXfTebvu19ik+6v6DcdK\r\n" \
"COqaV2tmE8AMKPUVJhyPJzWdJlJkRphuVwzQ1/7JOZoiQslVBB49w+csJD3npWo5\r\n" \
"mBksPZU7lqCLET+dazmRvPj41B9k+qxhhGauvs96ZRsk7eSKDlS2KwKsDO4n3KYV\r\n" \
"2KsFfOpMd9pzC2m6x/haYq98x1/UJSHKVWfUdwIDAQABAoIBAQDQVrvqDbNmNSwn\r\n" \
"YwmwhRyu9yEwrlHO1AUhs7aMce5mLBfAf2v4hkdh5hLhWpbxeb07zqKoKZES2XIZ\r\n" \
"n0EJm90wTQJMKCdPcAjuSj4Po2uWm+4urob9yyZ1QS0lpXGESNa9pzMVDCMfDjSE\r\n" \
"vE9QrQFrCK1slPVKRdlHa38NI0EX8ialRtvkQT/UMaNsXpGtLNVqrdcH3KDPiqN6\r\n" \
"DFP7r8FgyOzLudYSbj56Ti4bzdCxy3xgOz+5UD/dxcJypmBLd4TfWE4zRGOY+Adq\r\n" \
"8vXuswxzzX7v6ELAqae9lR8FbOu06u+xYe/Hhrb4Em0Cxd2z+4Zw49m0Msy3217V\r\n" \
"WIWcFfuBAoGBAPjZqEJKLWkqWqNu1ILCU50bEKBxf+f6EGbAv49mzuFNGs40DqPz\r\n" \
"FluLjgqpzpYqKqSwSshWZh15HQZFQ7k2xgldpRRCJ+mnrc6wSGH0KrEWU5BAz3vW\r\n" \
"tSZyJN8lo98ktQhSNDE7FthRdx+6dshIlafkdbexIOpcb6ZtF5lTZ26VAoGBAOkL\r\n" \
"9+GStslhUcOsDBjhKpkszuX8pJz+8t+rSwy1X7k9yCC4Cz93KiuFJlo0JDi9RL5A\r\n" \
"qQ8Jf3ApF6NgARAp4qQP5xH88kMJiBRouVm8xus2Vt2UmbvPKg150CstR3xeTpQa\r\n" \
"/GNACkt8AkYiXRKyI61OTCfbtMLCTHAchPIxy4/bAoGBAPgA44F9L5iZj09FyyCt\r\n" \
"zmrKaF2d/90PCH1/JuohiZhcIZTTqKuYPfXqNRtHdA2P5IPQ9haGlKpW46g2K3JQ\r\n" \
"tjjrTPPNor1oUP2mDd0hW9K0737aOG2w40R3iWuitZhTmt+6HS3bN79KITBLwsmE\r\n" \
"HTH/q5nwO1+V0+fG3Tf/ORupAoGAO3vqkZE5Rr2oeSF5FQCkNuTRCrMp8UjCBYVb\r\n" \
"aqsA++9hHbjcZh6sjN83ot6cQD9PRKCMhmIOPTq/5dujadTHHMlSWa0OyT2tlkgE\r\n" \
"x3r/6xm7omNDukRun3HwSJUOIhiQRg19TngSKKJGklBDIXqG0L2jgqj5wpyFljgx\r\n" \
"VwCOzPECgYBAhsijfxRdt315U7Z7zH9Sy5xWNunkB0N2XgXTsCtKLMP0mHVjuAP4\r\n" \
"kl1MPmUGHTkywMS6eUNsGA0qnqCBVoqY6v/H1a/lSBYd6Cr5T2kUxNckAOSHgG4c\r\n" \
"PySBRykpK8b4SLqfzAeW7xChhGI0eaJWzaPcW6hy/2/gNHqTQ0WEGQ==\r\n" \
"-----END RSA PRIVATE KEY-----\r\n";
const size_t mqtt_mosquitto_client_private_key_len = sizeof(mqtt_mosquitto_client_private_key);


const char mqtt_ecs_ca_crt[]=
"-----BEGIN CERTIFICATE-----\r\n" \
"MIIDpjCCAo6gAwIBAgIUfDwa864quY4Vx9k42SSQ8LTJdggwDQYJKoZIhvcNAQEL\r\n" \
"BQAwZDELMAkGA1UEBhMCQ04xDjAMBgNVBAgMBVN0YXRlMQ0wCwYDVQQHDARDaXR5\r\n" \
"MRUwEwYDVQQKDAxPcmdhbml6YXRpb24xEDAOBgNVBAsMB09yZ1VuaXQxDTALBgNV\r\n" \
"BAMMBE15Q0EwHhcNMjUwNzIzMDkzOTAwWhcNMzUwNzIxMDkzOTAwWjBkMQswCQYD\r\n" \
"VQQGEwJDTjEOMAwGA1UECAwFU3RhdGUxDTALBgNVBAcMBENpdHkxFTATBgNVBAoM\r\n" \
"DE9yZ2FuaXphdGlvbjEQMA4GA1UECwwHT3JnVW5pdDENMAsGA1UEAwwETXlDQTCC\r\n" \
"ASIwDQYJKoZIhvcNAQEBBQADggEPADCCAQoCggEBAJk5GAmISqgak3FvxkBZNloy\r\n" \
"0xP7SnZuqUyrtt0zDF25IZrAngptUyydGzR6ZJhPeejKZ5vW7AGrKMybwyV/Sp1N\r\n" \
"qJI3yaB/OWBQr7nkZDi249NmqabbGRbt9zXV47kAi/XkQqBK85Ct1RcACdRSnze0\r\n" \
"+EdkDwtblUgxjLyRNXQdCPFydv5GePDK9b5eT4gJF93YrEflZk1TiJgfvfS78VqU\r\n" \
"Z2MEDdZqv5jW9GpGhV2ssi4yOsT28+++z0mj1Hc0HSOfxD5oj5zLjM/oCUEKApgX\r\n" \
"pLnLRGu5Q8xhDp9KNJ/yrZFFy+ZeWDqf58EULM5dZ4ohguT9+O9KiBw7eEglDr8C\r\n" \
"AwEAAaNQME4wHQYDVR0OBBYEFC0vAGmMcUYPiSMB6ik/C64XLGA2MB8GA1UdIwQY\r\n" \
"MBaAFC0vAGmMcUYPiSMB6ik/C64XLGA2MAwGA1UdEwQFMAMBAf8wDQYJKoZIhvcN\r\n" \
"AQELBQADggEBAGP6IOQeep+WOHG78QG0QIMXbxApaL/uqhqPd/wPDNfGoMtOSCPw\r\n" \
"/JCWR+cRef9qhWVZZMEHYdHlygIqBGIja8DQRJ3h0p1/wwKZtbHZb2/S5+1XI3SA\r\n" \
"ky2a3+toPDE688JSS/iXOZAp9BTCcNV/xrJM4Zi/RR85LQicEF8EQ6kLGlwkkagK\r\n" \
"mE+RUlCX9OzHzDKVX2DOndglgQp1TGm+RRElyLDOA7ejSt/1RfncpZDsJ4frv6Zo\r\n" \
"pbq/fqIPEcqzIIfcA9f1v5FkiA1tQ2nrXNXNBIKOch0TQo7ZYNXH8DagMqlQyP0k\r\n" \
"TdKp0C/KI9FN/6Ca9Y6PrOvB2IC7qhYCiuA=\r\n" \
"-----END CERTIFICATE-----";
const size_t mqtt_ecs_ca_crt_len = sizeof(mqtt_ecs_ca_crt);

const char mqtt_ecs_cli_crt[]=
"-----BEGIN CERTIFICATE-----\r\n" \
"MIIDmjCCAoKgAwIBAgIUTiqtkv8NhvHXL5g7eDvMLKCX4CowDQYJKoZIhvcNAQEL\r\n" \
"BQAwZDELMAkGA1UEBhMCQ04xDjAMBgNVBAgMBVN0YXRlMQ0wCwYDVQQHDARDaXR5\r\n" \
"MRUwEwYDVQQKDAxPcmdhbml6YXRpb24xEDAOBgNVBAsMB09yZ1VuaXQxDTALBgNV\r\n" \
"BAMMBE15Q0EwHhcNMjUwNzIzMDk0OTQyWhcNMzUwNzIxMDk0OTQyWjBmMQswCQYD\r\n" \
"VQQGEwJDTjEOMAwGA1UECAwFU3RhdGUxDTALBgNVBAcMBENpdHkxFTATBgNVBAoM\r\n" \
"DE9yZ2FuaXphdGlvbjEQMA4GA1UECwwHT3JnVW5pdDEPMA0GA1UEAwwGY2xpZW50\r\n" \
"MIIBIjANBgkqhkiG9w0BAQEFAAOCAQ8AMIIBCgKCAQEAkdmjbg8VuV4BDvkbx/24\r\n" \
"E7OOkDRr1nLMSMVrFaWzqjHWg/IMOg1SE+EcgG6UAkGr0N9h419cDBi+YsPfNbvx\r\n" \
"JRlcm9DnlR0ObQnAwtj3v22VvTh3WOMaQicI0gHu+zBX9TDnVm9WHL8Xg6Ydcnh8\r\n" \
"IMGxnjeRJP0fzh8YporfNVUfQlY0GacZ0rKz4JMh2x3bZ4q2zvcpcg1hmGbzKH5Y\r\n" \
"jZiGouYGmFQB3gEkgkoUwA2Mqa7ktjXFhwg5cODiC2AYOgC98ZwStata2XMXF5A1\r\n" \
"nJD654pjQ9ra0UMhmw15Gx/9ziEx5flak5NPVqXecBuB3fGLIccaNv2QUNNH3uaS\r\n" \
"qwIDAQABo0IwQDAdBgNVHQ4EFgQUR19XVFfhRSJ7KzszWvSbFUm1CsQwHwYDVR0j\r\n" \
"BBgwFoAULS8AaYxxRg+JIwHqKT8LrhcsYDYwDQYJKoZIhvcNAQELBQADggEBAIiF\r\n" \
"dcYzPTL4Nbl48doZlu+Y2fg4WoRtsUo6GzZ+c5Y7ybA2reP7R3zG/XC2zIwmTIjZ\r\n" \
"DWh7ujEubzYKIoGYka7LCSlSqPGsocTzP3rRkWGWPf+q7ouYlgHPe+1aDGpxL3rO\r\n" \
"V5lVEDbAyWidfZcUp7Rt0vYYI/ApvPkfEJMpYMgC4vgNYixG943ymVMwKGg1t/8l\r\n" \
"/DZj/rGfU8PKybeViM61vOJjKliJ6D48ra9FO35dPElicad/HqeIv7YQ8M674rgu\r\n" \
"YddFCcmhaoYjaLoifZPGIdeIXODOYMOzaA0pE5N1etYfHIQNV4udSOt9i6miRURH\r\n" \
"7tCiRjwgom7OlQ+l29c=\r\n" \
"-----END CERTIFICATE-----";
const size_t mqtt_ecs_cli_crt_len = sizeof(mqtt_ecs_cli_crt);

const char mqtt_ecs_cli_key[]=
"-----BEGIN PRIVATE KEY-----\r\n" \
"MIIEvAIBADANBgkqhkiG9w0BAQEFAASCBKYwggSiAgEAAoIBAQCR2aNuDxW5XgEO\r\n" \
"+RvH/bgTs46QNGvWcsxIxWsVpbOqMdaD8gw6DVIT4RyAbpQCQavQ32HjX1wMGL5i\r\n" \
"w981u/ElGVyb0OeVHQ5tCcDC2Pe/bZW9OHdY4xpCJwjSAe77MFf1MOdWb1YcvxeD\r\n" \
"ph1yeHwgwbGeN5Ek/R/OHximit81VR9CVjQZpxnSsrPgkyHbHdtnirbO9ylyDWGY\r\n" \
"ZvMofliNmIai5gaYVAHeASSCShTADYypruS2NcWHCDlw4OILYBg6AL3xnBK1q1rZ\r\n" \
"cxcXkDWckPrnimND2trRQyGbDXkbH/3OITHl+VqTk09Wpd5wG4Hd8Yshxxo2/ZBQ\r\n" \
"00fe5pKrAgMBAAECggEARZkXEVp2ceXnWGdMOAOdVx1sbujs+sD+Nc2rO4G+ef1d\r\n" \
"Ucprxjn8DEt0R988ltUSsdIfCprDOGyIUWYJukEMojj3hc1K7U+XxjWMvA5ALyOS\r\n" \
"fGCZJxv8OEwbO+e7TDd2CaWEBy2K6J3RkTtwOuM+zHzRjuASTZXSmxAgubx0JiTX\r\n" \
"iBfL3m3/x05kHuJ6CZnrunfQg1pZgCi5VJ/tTSRqF73xfCLduaWNL2x36OzYzT8i\r\n" \
"Of+daZDeViI2LlgLSoOyd46QBtE/z6zP7AAUM/Yp2YcEDW3wDb1RuhE9ZBPERlA/\r\n" \
"xsG/17OL0ag2dwn+vf3PqbR4qf+KmqkdFJIrhJ/FdQKBgQDH02fLQVcNzD8Ij+w6\r\n" \
"57KmTHwTg1CD/keoYbNqEHrPcEpb06BDY6Oi0GcDbEtWX3aUqljECPgY/TTH9MjS\r\n" \
"2Pb+kRu6cqkz3Pis/i7+Uv/3Z9H+O9x/quiBqd97JsnuXy2EF9XY0OdNdW4JWnsc\r\n" \
"E1aTczCNkAprSSwjvXsQbPIhzwKBgQC62db+h4tGIUJTVd6gv5gzy/95R8FwlG2N\r\n" \
"yPB2nzOF7+TiFPW223xMZdYFt6jJTfzoQ1yykDhEnW9LjAesnk/2Ly7gwIcAH1+f\r\n" \
"8CG3+Ep36RwlNRZAIgP9MOB+LFExavKzJvCEXHwXKxZQEFdj5uWSNA4Ryd+2u4bL\r\n" \
"wDiwJagEZQKBgHrUw5+YSYfMvg5oUcCfvhwlNbvU40BPpQKnE98lxCgREVRC0Oe7\r\n" \
"rtGdI0ViYyjzw3N9BtVx4feSZchn+q5I+gLfddj1NHcR5LaKBJ8GrBsLcXTCnTbI\r\n" \
"+uUBY8NSw5vIW7Uv5Z7CQvxFK9+KA9TtOjGnA/hwy0bJkt1hUu102p3XAoGAC+ub\r\n" \
"2K8jBn1WsuRWiKDQf/VyvfUC9UCy4InCNX8glVnhmz7FEj5cZq9UgRbfcMBF8zdg\r\n" \
"8Y9b15zHneU4FB4hcc4+yl3d/vcBbb2vGQKBFbdMcV86pSrGYF++4q3HHET7aMyC\r\n" \
"KZ+Q1xWLnd39BUWUvcgOYbokSI8cIWGI/EvatTUCgYARh4c8vFNoHlJuwIqQhi7+\r\n" \
"p9hhiqiVfkPqxBwFfhWnidVEaz2FyzMj445tiTzKD18VZNpuheHx2iXEm2usz+ZM\r\n" \
"z13CNzxY6sJJa4/PfpdAUqeeiZUt2AxfD9iNXpqYTOXJ2WOIJb4kLlFfZ62W0NNq\r\n" \
"kB2tuptEys/+Iw3uRpKtzw==\r\n" \
"-----END PRIVATE KEY-----";
const size_t mqtt_ecs_cli_key_len = sizeof(mqtt_ecs_cli_key);

const u8_t mqtt_psk[] = {0x12, 0x34, 0x56, 0x78};
const char mqtt_psk_identity[] = "my_psk_test";
