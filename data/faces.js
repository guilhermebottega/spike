(function(){
  var groups = [
    {key:"positive",label:"Positivas",items:[
      ["happy","Feliz","round","smile","happy","blink",1,1400],["very_happy","Muito feliz","round","grin","happy","double_blink",1,1200],
      ["excited","Empolgado","wide","open","up","bounce",1,950],["euphoric","Eufórico","star","biglaugh","up","sparkle",1,1300],
      ["soft_smile","Sorriso discreto","round","small","flat","idle",1,1800],["mischievous","Sorriso malicioso","side","smirk","slant","wink",2,1500],
      ["proud","Orgulhoso","half","smirk","up","idle",1,1600],["relieved","Aliviado","closed","smile","soft","exhale",1,1500],
      ["affectionate","Carinhoso","heart","smile","happy","float",1,1700],["grateful","Grato","round","smile","soft","nod",1,1600],
      ["in_love","Apaixonado","heart","small","happy","heart_pulse",1,1500],["laughing","Rindo","happy","laugh","up","laugh",1,850],
      ["belly_laugh","Gargalhando","closed","biglaugh","up","shake",2,1000],["wink","Piscadela","wink","smile","up","wink",1,650],
      ["pleased","Satisfeito","narrow","smile","happy","idle",1,1700],["sparkle","Encantado","star","smile","up","twinkle",2,1300]
    ]},
    {key:"attention",label:"Atenção",items:[
      ["neutral","Neutro","round","flat","flat","blink",1,1800],["blink","Piscando","closed","small","flat","blink",1,400],
      ["observing","Observando","round","small","flat","scan",1,1800],["attentive","Prestando atenção","wide","small","up","focus",1,1700],
      ["focused","Concentrado","narrow","flat","slant","focus",2,1800],["thinking","Pensando","side","small","up","think",2,1800],
      ["analyzing","Analisando","focus","flat","slant","scan",2,1900],["curious","Curioso","wide","small","up","tilt",1,1500],
      ["interested","Interessado","round","smile","up","lean",1,1500],["listening","Escutando","round","small","up","listen",1,1600],
      ["looking_left","Olhando à esquerda","side","small","flat","look_left",1,1000],["looking_right","Olhando à direita","side","small","flat","look_right",1,1000],
      ["waiting","Esperando resposta","round","small","flat","idle",1,2100],["explaining","Explicando","round","open","up","talk",1,900],
      ["reading","Lendo","half","flat","slant","look_down",1,1800],["distracted","Distraído","round","wavy","up","look_around",1,1500]
    ]},
    {key:"negative",label:"Reações",items:[
      ["sad","Triste","sad","frown","sad","droop",1,1700],["disappointed","Decepcionado","half","frown","sad","sigh",1,1700],
      ["downcast","Desanimado","sleepy","droop","sad","droop",1,2000],["sleepy","Sonolento","sleepy","small","sad","heavy_blink",1,1900],
      ["exhausted","Muito cansado","closed","flat","sad","heavy_blink",1,2100],["bored","Entediado","half","flat","flat","slow_blink",1,2100],
      ["playful_annoyed","Irritado de brincadeira","angry","smirk","angry","twitch",2,1100],["frustrated","Frustrado","angry","zigzag","angry","shake",2,1300],
      ["confused","Confuso","uneven","wavy","slant","tilt",1,1400],["suspicious","Desconfiado","side","small","slant","side_eye",2,1400],
      ["scared","Assustado","wide","small","worried","tremble",2,850],["surprised","Surpreso","wide","gasp","up","pop",2,650],
      ["blushing","Envergonhado","closed","small","sad","blush",1,1300],["worried","Preocupado","wide","frown","worried","tremble",2,1600],
      ["crying","Chorando cartoon","sad","frown","sad","tears",2,1500],["complaining","Reclamando","narrow","wavy","angry","talk",2,1200]
    ]},
    {key:"special",label:"Especiais",items:[
      ["wide_eyes","Olhos arregalados","wide","small","up","pop",2,650],["half_lidded","Olhos semicerrados","half","flat","slant","idle",1,1900],
      ["side_eye","Olhar de lado","side","smirk","slant","side_eye",1,1500],["dizzy","Olhos girando","spiral","open","up","spin",2,1200],
      ["judging","Cara de julgamento","half","smirk","slant","side_eye",2,1700],["clueless","Não entendi nada","uneven","wavy","up","tilt",1,1500],
      ["yawn","Bocejo","sleepy","yawn","sad","yawn",1,1300],["star_eyes","Olhos de estrela","star","open","up","sparkle",2,1500],
      ["money_eyes","Cifrões nos olhos","dollar","smirk","up","twinkle",2,1500],["heart_eyes","Olhos de coração","heart","smile","happy","heart_pulse",2,1400],
      ["closed_smile","Olhos fechados com sorriso","closed","smile","happy","idle",1,1600],["tongue","Língua de fora","wink","tongue","up","wink",1,1000],
      ["exaggerated_scare","Susto exagerado","wide","gasp","worried","tremble",2,600],["evil_laugh","Risada maligna","narrow","biglaugh","angry","laugh",2,1000],
      ["glitch","Falha simulada","glitch","zigzag","none","glitch",3,700],["robot","Modo robô","robot","robot","flat","scan",1,1500],
      ["party","Modo festa","star","biglaugh","up","sparkle",1,1500],["gamer","Modo gamer","focus","small","slant","focus",1,1600],
      ["silent","Modo silencioso","closed","flat","flat","idle",1,2200],["focus_mode","Modo foco","narrow","flat","slant","focus",2,2100],
      ["loading","Carregando","spiral","small","up","spin",1,1200],["low_battery","Bateria fraca","sleepy","frown","sad","low_battery",3,2200],
      ["updating","Atualizando","robot","small","flat","scan",2,1800],["farewell","Despedida","wink","smile","happy","wave",1,1400],
      ["celebration","Comemoração","star","biglaugh","up","bounce",2,1200],["buffering","Aguardando conexão","spiral","flat","flat","spin",2,1400],
      ["hug","Abraço","closed","smile","happy","float",1,1500],["curious_peek","Espiadinha curiosa","side","small","up","peek",1,1200]
    ]}
  ];
  var faces=[];
  groups.forEach(function(group){group.items.forEach(function(item){
    faces.push({id:item[0],name:item[1],category:group.key,categoryLabel:group.label,eyes:item[2],mouth:item[3],brows:item[4],animation:item[5],priority:item[6],durationMs:item[7],manual:true,automatic:group.key!=="special"&&item[6]<3,canvas:{width:128,height:64}});
  })});
  window.SPIKE_FACE_CATALOG=faces;
})();