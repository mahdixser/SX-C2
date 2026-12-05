#pragma once

typedef struct { const char *user; const char *pass; } cred_t;

static const cred_t MIRAI_CREDS[] = {
    { "root",          "xc3511"            },
    { "root",          "vizxv"             },
    { "root",          "admin"             },
    { "admin",         "admin"             },
    { "root",          "888888"            },
    { "root",          "xmhdipc"           },
    { "root",          "default"           },
    { "root",          "juantech"          },
    { "root",          "123456"            },
    { "root",          "54321"             },
    { "support",       "support"           },
    { "root",          ""                  },
    { "admin",         "password"          },
    { "root",          "root"              },
    { "root",          "12345"             },
    { "user",          "user"              },
    { "admin",         ""                  },
    { "root",          "pass"              },
    { "admin",         "admin1234"         },
    { "root",          "1111"              },
    { "admin",         "smcadmin"          },
    { "admin",         "1111"              },
    { "root",          "666666"            },
    { "root",          "password"          },
    { "root",          "1234"              },
    { "root",          "klv123"            },
    { "Administrator", "admin"             },
    { "service",       "service"           },
    { "supervisor",    "supervisor"        },
    { "guest",         "guest"             },
    { "guest",         "12345"             },
    { "guest",         ""                  },
    { "admin1",        "password"          },
    { "administrator", "1234"              },
    { "666666",        "666666"            },
    { "888888",        "888888"            },
    { "ubnt",          "ubnt"              },
    { "root",          "klv1234"           },
    { "root",          "Zte521"            },
    { "root",          "hi3518"            },
    { "root",          "jvbzd"             },
    { "root",          "anko"              },
    { "root",          "zlxx."             },
    { "root",          "7ujMko0vizxv"      },
    { "root",          "7ujMko0admin"      },
    { "root",          "system"            },
    { "root",          "ikwb"              },
    { "root",          "dreambox"          },
    { "root",          "user"              },
    { "root",          "realtek"           },
    { "root",          "00000000"          },
    { "admin",         "1111111"           },
    { "admin",         "1234"              },
    { "admin",         "12345"             },
    { "admin",         "54321"             },
    { "admin",         "123456"            },
    { "admin",         "7ujMko0admin"      },
    { "admin",         "1234567890"        },
    { "admin",         "pass"              },
    { "admin",         "meinsm"            },
    { "tech",          "tech"              },
    { "mother",        "fucker"            },
};
#define MIRAI_CREDS_COUNT (int)(sizeof(MIRAI_CREDS)/sizeof(MIRAI_CREDS[0]))

static inline int is_telnet_port(uint16_t p) {
    return p==23||p==2323||p==7547||p==48101||p==23231||p==7574;
}
static inline int is_http_port(uint16_t p) {
    return p==80||p==81||p==82||p==83||p==84||p==85||
           p==8000||p==8008||p==8080||p==8081||p==8082||p==8083||
           p==8085||p==8086||p==8088||p==8090||p==8181||p==8443||
           p==8888||p==9000||p==9090||p==9999||p==443||p==4443;
}
