function point_plotter_gui()
    % GUI приложение для рисования точек на сетке 128x128 с выбором цвета
    % Поддерживает симметрию, вращательную симметрию для N игроков и экспорт в XML

    % Создаем главное окно
    fig = figure('Name', 'Интерактивный построитель точек', ...
                 'NumberTitle', 'off', ...
                 'Position', [100, 100, 1100, 800], ...
                 'MenuBar', 'none', ...
                 'ToolBar', 'none', ...
                 'Resize', 'on', ...
                 'CloseRequestFcn', @closeApp);
    
    % Определяем цвета (8 цветов)
    colors = [
        1 0 0;      % Красный
        0 1 0;      % Зеленый
        0 0 1;      % Синий
        1 1 0;      % Желтый
        1 0 1;      % Магента
        0 1 1;      % Циан
        1 0.5 0;    % Оранжевый
        0.5 0 1     % Фиолетовый
    ];
    
    colorNames = {'Красный', 'Зеленый', 'Синий', 'Желтый', ...
                  'Магента', 'Циан', 'Оранжевый', 'Фиолетовый'};
    
    % Типы зданий
buildingTypes = {
    'SmallCity', 'Малый город';
    'Alchemy Workshop', 'Алхимическая мастерская';
    'Big Huge Salamander Nest', 'Огромное гнездо саламандр';
    'Camp', 'Лагерь';
    'Cave', 'Пещера';
    'Condottieri Outpost', 'Аванпост кондотьеров';
    'Engraver', 'Гравер';
    'Glass Spire', 'Стеклянный шпиль';
    'Heretic Hideaway', 'Убежище еретиков';
    'Inn', 'Таверна';
    'Large Salamander Nest', 'Большое гнездо саламандр';
    'Mining Company', 'Горнодобывающая компания';
    'Oasis', 'Оазис';
    'Pantheon', 'Пантеон';
    'Power Plant', 'Электростанция';
    'Reliquary', 'Реликварий';
    'Salamander Nest', 'Гнездо саламандр';
    'Sepulcher', 'Гробница';
    'Shaman Stones', 'Камни шамана';
    'Trading Post', 'Торговый пост';
    'Transmuter', 'Трансмутатор';
    'Treasure Hoard', 'Сокровищница'
    'Vault', 'Склеп'
};

% Добавляем пункт "Custom..." для своего типа
buildingTypesList = [buildingTypes(:,1); 'Custom...'];
    
    % Типы защитников (уникальные, отсортированы)
    defenderTypes = {
        'Default',                  'Обычный';
        'Adult Salamander',         'Adult Salamander';
        'Afreet',                   'Afreet';
        'Air Cruiser',              'Air Cruiser';
        'Air Destroyer',            'Air Destroyer';
        'Armored Beast',            'Armored Beast';
        'ARMOREDMANTA',             'ARMOREDMANTA';
        'Barbarian',                'Barbarian';
        'Berserker high',           'Berserker high';
        'Berserker Rider',          'Berserker Rider';
        'Burning Cloud Unit',       'Burning Cloud Unit';
        'Burrowing Spider',         'Burrowing Spider';
        'Cave Drake',               'Cave Drake';
        'Chicken Rider Summoned',   'Chicken Rider Summoned';
        'Clockwork Foreman',        'Clockwork Foreman';
        'Clockwork Man',            'Clockwork Man';
        'Clockwork Miner',          'Clockwork Miner';
        'Clockwork Sniper',         'Clockwork Sniper';
        'Clockwork Spider',         'Clockwork Spider';
        'Condottieri Cannon',       'Condottieri Cannon';
        'Condottieri Dragoon',      'Condottieri Dragoon';
        'Condottieri Knight',       'Condottieri Knight';
        'Condottieri Soldier',      'Condottieri Soldier';
        'Condottieri Swordsman',    'Condottieri Swordsman';
        'Cuotl Master Unit',        'Cuotl Master Unit';
        'Cuotl Master Unit 2',      'Cuotl Master Unit 2';
        'Dark Walker',              'Dark Walker';
        'Death Snake',              'Death Snake';
        'Defender',                 'Defender';
        'Desert Walker',            'Desert Walker';
        'Dirigible',                'Dirigible';
        'Doge Guard MP',            'Doge Guard MP';
        'Doge Walker MP',           'Doge Walker MP';
        'DRACULA',                  'DRACULA';
        'Dune Manta',               'Dune Manta';
        'Dune Scorpion',            'Dune Scorpion';
        'Dune Walker',              'Dune Walker';
        'Elder Giant Glass Spider', 'Elder Giant Glass Spider';
        'Elder Glass Dragon',       'Elder Glass Dragon';
        'Elder Salamander',         'Elder Salamander';
        'Elite Death Snake',        'Elite Death Snake';
        'Elite Greater Idol',       'Elite Greater Idol';
        'Elite Quetzal',            'Elite Quetzal';
        'Elite Storm Disk',         'Elite Storm Disk';
        'Elite Sun Cannon',         'Elite Sun Cannon';
        'Elite Sun Jaguar',         'Elite Sun Jaguar';
        'Fallen Idol',              'Fallen Idol';
        'Fallen Jaguar',            'Fallen Jaguar';
        'Fallen Priest',            'Fallen Priest';
        'Fallen Sentinel',          'Fallen Sentinel';
        'Fallen Snake',             'Fallen Snake';
        'Fire Elemental',           'Fire Elemental';
        'Fire Golem',               'Fire Golem';
        'Fire Scout',               'Fire Scout';
        'FRANKENSTEIN',             'FRANKENSTEIN';
        'Giant Glass Golem',        'Giant Glass Golem';
        'Giant Glass Spider',       'Giant Glass Spider';
        'Giant Glass Spider Summoned', 'Giant Glass Spider Summoned';
        'Glass Cannon',             'Glass Cannon';
        'Glass Cannon Poison',      'Glass Cannon Poison';
        'Glass Dragon Start',       'Glass Dragon Start';
        'Glass Golem Poison',       'Glass Golem Poison';
        'Glass Golem Start',        'Glass Golem Start';
        'Glass Heartseeker',        'Glass Heartseeker';
        'Glass Horror Unit',        'Glass Horror Unit';
        'Glass Scorpion',           'Glass Scorpion';
        'Glass Spider',             'Glass Spider';
        'Greater Idol',             'Greater Idol';
        'Guardian',                 'Guardian';
        'Gun Flyer',                'Gun Flyer';
        'Hardy Miner',              'Hardy Miner';
        'Heartseeker',              'Heartseeker';
        'Heretic',                  'Heretic';
        'Hiding Walker',            'Hiding Walker';
        'High Priest',              'High Priest';
        'Holy Ark',                 'Holy Ark';
        'Imperial Fusilier',        'Imperial Fusilier';
        'Imperial Grenadier',       'Imperial Grenadier';
        'Imperial Musketeer',       'Imperial Musketeer';
        'Juggernaut',               'Juggernaut';
        'Juvenile Salamander',      'Juvenile Salamander';
        'King Leviathan',           'King Leviathan';
        'Kuk',                      'Kuk';
        'Land Leviathan',           'Land Leviathan';
        'Lava Spider',              'Lava Spider';
        'Magic Bottle',             'Magic Bottle';
        'Magic Whirlwind',          'Magic Whirlwind';
        'Magic Wind',               'Magic Wind';
        'Magus Grunt',              'Magus Grunt';
        'Marid',                    'Marid';
        'Marid Upgrade',            'Marid Upgrade';
        'Mega Glass Golem',         'Mega Glass Golem';
        'Molten Afreet',            'Molten Afreet';
        'Moon God (CTW)',           'Moon God (CTW)';
        'Moon Gorilla',             'Moon Gorilla';
        'MP Zeke 4',                'MP Zeke 4';
        'Pirata Flyer',             'Pirata Flyer';
        'Queen Salamander',         'Queen Salamander';
        'Quetzal',                  'Quetzal';
        'Renegade Musketeer',       'Renegade Musketeer';
        'Rocket Launcher',          'Rocket Launcher';
        'Rukh',                     'Rukh';
        'Sand Dragon',              'Sand Dragon';
        'Sand Horror',              'Sand Horror';
        'Scavenger Flyer',          'Scavenger Flyer';
        'Scavenger Grunt',          'Scavenger Grunt';
        'Scavenger Miner',          'Scavenger Miner';
        'Scavenger Spider',         'Scavenger Spider';
        'Scorpion Rider',           'Scorpion Rider';
        'Scout Eye',                'Scout Eye';
        'Scout Flyer',              'Scout Flyer';
        'Sentinel',                 'Sentinel';
        'Siege Elephant',           'Siege Elephant';
        'Siege Zeppelin',           'Siege Zeppelin';
        'Spirit',                   'Spirit';
        'Spiritchief',              'Spiritchief';
        'Spiritchief2',             'Spiritchief2';
        'Storm Disk',               'Storm Disk';
        'Storm Eagle',              'Storm Eagle';
        'Sun Cannon',               'Sun Cannon';
        'Sun Jaguar',               'Sun Jaguar';
        'Terracota Clockwork Man',  'Terracota Clockwork Man';
        'Thuran, the Sky Inferno',  'Thuran, the Sky Inferno';
        'Unholy Ark',               'Unholy Ark';
        'Walker Upgrade',           'Walker Upgrade';
        'Walker Upgrade 2',         'Walker Upgrade 2';
        'Whirling Walker',          'Whirling Walker';
        'Whirling Walker Upgrade',  'Whirling Walker Upgrade';
        'Whirling Walker Upgrade 2','Whirling Walker Upgrade 2';
        'Wild Elder Salamander',    'Wild Elder Salamander';
        'Wild Adult Salamander',    'Wild Adult Salamander';
        'Wild Juvenile Salamander', 'Wild Juvenile Salamander'
    };

    % Константы
    SCALE_COORD = 768;  % Coord = Wcoord * 192 * 4
    mapSize = 128;     % размер карты в координатах редактора
    MAP_CENTER = mapSize / 2;  % центр карты (mapSize/2)
    
    % Создаем оси для рисования с инвертированной Y
    ax = axes('Parent', fig, ...
              'Units', 'pixels', ...
              'Position', [50, 60, 550, 540], ...
              'XLim', [0, mapSize], ...
              'YLim', [0, mapSize], ...
              'XLimMode', 'manual', ...
              'YLimMode', 'manual', ...
              'Box', 'on', ...
              'XTick', 0:16:mapSize, ...
              'YTick', 0:16:mapSize, ...
              'XGrid', 'on', ...
              'YGrid', 'on', ...
              'GridLineStyle', '--', ...
              'GridAlpha', 0.3, ...
              'FontSize', 10, ...
              'DataAspectRatio', [1 1 1], ...
              'PlotBoxAspectRatio', [1 1 1], ...
              'YDir', 'reverse');
    
    xlabel(ax, 'X координата');
    ylabel(ax, 'Y координата');
    title(ax, 'Кликните на сетку для добавления точки', 'FontSize', 12);
    axis(ax, 'equal');
    hold(ax, 'on');

    % Панель выбора размера карты
    uicontrol('Parent', fig, 'Style', 'text', 'String', 'Размер карты:', ...
              'FontSize', 10, 'Units', 'pixels', 'Position', [50, 630, 100, 20]);
    mapSizeEdit = uicontrol('Parent', fig, 'Style', 'edit', 'String', '128', ...
                            'FontSize', 10, 'Units', 'pixels', 'Position', [155, 630, 50, 22], ...
                            'Callback', @(src,~) updateMapSize(str2double(get(src,'String'))));
    
    % Рисуем линии симметрии
    symLineX = line(ax, [mapSize/2, mapSize/2], [0, mapSize], 'Color', [0.5, 0.5, 0.5], ...
                    'LineStyle', '--', 'LineWidth', 1.5, 'Visible', 'off', 'Tag', 'symX');
    symLineY = line(ax, [0, mapSize], [mapSize/2, mapSize/2], 'Color', [0.5, 0.5, 0.5], ...
                    'LineStyle', '--', 'LineWidth', 1.5, 'Visible', 'off', 'Tag', 'symY');
    symLineDiag1 = line(ax, [0, mapSize], [0, mapSize], 'Color', [0.5, 0.5, 0.5], ...
                        'LineStyle', ':', 'LineWidth', 1.5, 'Visible', 'off', 'Tag', 'symDiag1');
    symLineDiag2 = line(ax, [0, mapSize], [mapSize, 0], 'Color', [0.5, 0.5, 0.5], ...
                        'LineStyle', ':', 'LineWidth', 1.5, 'Visible', 'off', 'Tag', 'symDiag2');
    
    set(ax, 'ActivePositionProperty', 'position');

    % Вписанный круг (граница карты)
    theta = linspace(0, 2*pi, 200);
    mapCircle = plot(ax, mapSize/2 + (mapSize/2)*cos(theta), mapSize/2 + (mapSize/2)*sin(theta), ...
                     'Color', [0.2, 0.2, 0.8, 0.3], 'LineWidth', 2, 'LineStyle', '-.');
    
    % Переменные для хранения данных
    points = [];
    buildingData = {};
    pointHandles = [];
    textHandles = [];
    pointCounter = 0;
    currentColor = 1;
    symXEnabled = false;
    symYEnabled = false;
    symDiag1Enabled = false;
    symDiag2Enabled = false;
    rotationSymmetryEnabled = false;
    stepSymmetryEnabled = false;   % пошаговая симметрия (одна копия)
    playerCount = 2;
    
    % Текущие настройки здания
    currentBuildingType = 1;
    currentDefenderType = 1;
    currentDefenderCount = 2;
    currentBuildingName = 'Village 0';
    
    % Переменная для списка защитников
    defenderList = {'2 x Default', '1 x Berserker'};
    customDefenderName = '';   % кастомное имя защитника

    % ========== ПЕРЕМЕННЫЕ ДЛЯ РЕСУРСОВ ==========
    resourceSize = 4;  % Размер залежи (3-12)
    resourceGatherers = 4;  % Количество сборщиков (РАВЕН РАЗМЕРУ!)
    resourceName = 'New Patch';
    resourceMode = false;
    resourceGroups = {'Resource'};  % Ячейковый массив с именами групп для ресурсов
    resourceCurrentGroupIndex = 1;  % Индекс активной группы для ресурсов
    resourceGroupData = {};  % Для каждой группы — массив индексов ресурсов
    resourceGroupData{1} = [];  % Инициализируем первую группу
    resourceGroupNames = {resourceName};  % отображаемое имя залежи для каждой группы ресурсов
    resourcePoints = [];  % Матрица [x, y, size, gatherers, groupIndex]
    resourceHandles = [];
    resourceTextHandles = [];
    resourceCounter = 0;

    % ========== ПЕРЕМЕННЫЕ ДЛЯ ВАРИАТИВНОСТИ ==========
    difficultyLevels = {'Easy', 'Medium', 'Hard'};
    difficultyDefenders = cell(1,3);  % {Easy, Medium, Hard} – в каждом ячейке cell array вариантов
    for i = 1:3
        difficultyDefenders{i} = {};   % начинаем с пустыми списками вариантов
    end
    selectedDifficulty = 1;  % выделенный уровень (1=Easy, 2=Medium, 3=Hard)

    % Хранилище сгенерированных Placement Rules
    placementRules = {};  % каждый элемент - struct с полями: name, type, chance, mixedGroups (cell array {name, multiplier}), dependant, exclusive

    % ========== ПЕРЕМЕННЫЕ ДЛЯ ГОРОДОВ (ВАРИАТИВНОСТЬ) ==========
    cityPoints = {};          % cell array: каждый элемент – матрица [x, y] всех точек города
    cityHandles = {};         % cell array: каждый элемент – массив графических handles
    cityTextHandles = {};     % cell array: каждый элемент – массив текстовых handles
    cityCounter = 0;
    cityDefenders = {};       % cell array: cityDefenders{i, lev} = массив индексов вариантов (пустой если не назначено)
    cityPlaceMode = false;
    selectedCity = 0;

    % ========== ПЕРЕМЕННЫЕ ДЛЯ UNUSED STARTS (НЕИСПОЛЬЗУЕМЫЕ СТАРТЫ) ==========
    unusedStartDefenders = zeros(1,3);   % индексы выбранных вариантов охраны (Easy, Medium, Hard)

    % ========== ПЕРЕМЕННЫЕ ДЛЯ РЕСУРСНЫХ СЛОТОВ (ВАРИАТИВНОСТЬ) ==========
    resourceSlotPoints = {};   % cell array точек
    resourceSlotHandles = {};
    resourceSlotTextHandles = {};
    resourceSlotCounter = 0;
    resourceSlotSizes = {};    % для каждого слота – вектор размеров
    resourceSlotPlaceMode = false;
    selectedResourceSlot = 0;

    % ========== ПЕРЕМЕННЫЕ ДЛЯ СЛОТОВ МАЛЫХ ЗДАНИЙ (ВАРИАТИВНОСТЬ) ==========
    buildingSlots = {};           % cell array точек слотов (аналогично cityPoints)
    buildingSlotHandles = {};
    buildingSlotTextHandles = {};
    buildingSlotCounter = 0;
    buildingSlotDefenders = {};   % cell array: buildingSlotDefenders{i, lev} = массив индексов вариантов
    buildingSlotPlaceMode = false;
    selectedBuildingSlot = 0;
    availableBuildingTypes = {};  % cell array строк – выбранные типы зданий для ротации
    customBuildingTypes = {};   % кастомные типы зданий (cell array строк)
    
    % ========== ПЕРЕМЕННЫЕ ДЛЯ СВЯЗАННЫХ ТОЧЕК ==========
    symmetryGroups = {};  % Массив групп симметрии
    pointToGroup = [];    % Для каждой точки - индекс группы симметрии
    
    % ========== ПЕРЕМЕННЫЕ ДЛЯ РЕЖИМОВ ==========
    placeMode = false;  % Режим размещения зданий
    resourceMode = false;  % Режим размещения ресурсов
    selectMode = false;  % Режим выбора здания на карте
    selectedBuilding = 0;  % Индекс выбранного здания
    moveMode = false;  % Режим перемещения
    moveTarget = 0;  % Индекс перемещаемого здания
    lastAddedPoints = [];  % Индексы последних добавленных точек (для undo)
   
    
    % ========== ПЕРЕМЕННЫЕ ДЛЯ MIXED ГРУПП ==========
    mixedGroups = {};  % Ячейковый массив с именами групп
    currentGroupIndex = 1;  % Индекс активной группы
    groupBuildings = {};  % Для каждой группы - массив индексов зданий
    
    % Создаем первую группу по умолчанию
    mixedGroups{1} = 'Mix_group_unique_name';
    groupBuildings{1} = [];
    
    % ========== ПЕРЕМЕННЫЕ ДЛЯ СТАРТОВЫХ ТОЧЕК ==========
    startPoints = [];  % Матрица [x, y, group]
    startPointHandles = [];
    startTextHandles = [];
    startCounter = 0;
    startGroup = 0;  % Группа стартовых точек (0-7)
    startPointMode = false;
    selectedStartPoint = 0;
    
    % ========== СОЗДАЕМ TABGROUP ==========
    tabGroup = uitabgroup('Parent', fig, ...
                          'Units', 'pixels', ...
                          'Position', [630, 60, 420, 540]);
    
    % ========== ВКЛАДКА 1: ЦВЕТ И ЗДАНИЕ ==========
    tab1 = uitab('Parent', tabGroup, 'Title', 'Цвет и здание');
    
    % Выбор цвета
    uicontrol('Parent', tab1, ...
              'Style', 'text', ...
              'String', 'Выберите цвет:', ...
              'FontSize', 10, ...
              'FontWeight', 'bold', ...
              'Units', 'pixels', ...
              'Position', [15, 490, 380, 22]);
    
    colorButtons = [];
    for i = 1:8
        row = floor((i-1)/4);
        col = mod(i-1, 4);
        
        btn = uicontrol('Parent', tab1, ...
                        'Style', 'pushbutton', ...
                        'Units', 'pixels', ...
                        'Position', [15 + col*90, 445 - row*40, 85, 30], ...
                        'String', colorNames{i}, ...
                        'BackgroundColor', colors(i,:), ...
                        'ForegroundColor', 'white', ...
                        'FontWeight', 'bold', ...
                        'FontSize', 7, ...
                        'UserData', i, ...
                        'Callback', @(src,~) selectColor(src));
        
        if i == currentColor
            set(btn, 'BackgroundColor', colors(i,:) * 0.7);
        end
        
        colorButtons = [colorButtons, btn];
    end
    
    % Разделительная линия
    uicontrol('Parent', tab1, ...
              'Style', 'text', ...
              'String', '──────────────────────────────', ...
              'FontSize', 10, ...
              'Units', 'pixels', ...
              'Position', [15, 395, 380, 15]);
    
    % Настройки здания
    uicontrol('Parent', tab1, ...
              'Style', 'text', ...
              'String', 'Настройки здания:', ...
              'FontSize', 10, ...
              'FontWeight', 'bold', ...
              'Units', 'pixels', ...
              'Position', [15, 365, 380, 22]); 
    
    % Тип здания
    uicontrol('Parent', tab1, ...
              'Style', 'text', ...
              'String', 'Тип здания:', ...
              'FontSize', 9, ...
              'HorizontalAlignment', 'left', ...
              'Units', 'pixels', ...
              'Position', [15, 335, 70, 18]);
    
    buildingPopup = uicontrol('Parent', tab1, ...
                              'Style', 'popupmenu', ...
                              'String', buildingTypesList, ...
                              'Units', 'pixels', ...
                              'Position', [90, 335, 200, 22], ...
                              'Callback', @(~,~) selectBuilding());
    
    % Поле для своего типа (появляется при выборе Custom...)
    customTypeEdit = uicontrol('Parent', tab1, ...
                               'Style', 'edit', ...
                               'String', '', ...
                               'Units', 'pixels', ...
                               'Position', [295, 335, 100, 22], ...
                               'Enable', 'off', ...
                               'Callback', @(~,~) updateCustomType());
    
    % Переменная для хранения своего типа
    customBuildingType = '';
    
    % Название
    uicontrol('Parent', tab1, ...
              'Style', 'text', ...
              'String', 'Название:', ...
              'FontSize', 9, ...
              'HorizontalAlignment', 'left', ...
              'Units', 'pixels', ...
              'Position', [15, 305, 65, 18]);
    
    buildingNameEdit = uicontrol('Parent', tab1, ...
                                 'Style', 'edit', ...
                                 'String', 'Village 0', ...
                                 'Units', 'pixels', ...
                                 'Position', [85, 305, 305, 22], ...
                                 'Callback', @(~,~) updateBuildingName());
    
    % Кнопка режима размещения
    uicontrol('Parent', tab1, ...
              'Style', 'pushbutton', ...
              'String', 'Режим размещения', ...
              'FontSize', 10, ...
              'FontWeight', 'bold', ...
              'Units', 'pixels', ...
              'Position', [15, 265, 180, 30], ...
              'BackgroundColor', [0.7, 1, 0.7], ...
              'Callback', @(~,~) togglePlaceMode());
    
    placeModeStatus = uicontrol('Parent', tab1, ...
                               'Style', 'text', ...
                               'String', 'Статус: ВЫКЛ', ...
                               'FontSize', 10, ...
                               'FontWeight', 'bold', ...
                               'ForegroundColor', [1, 0, 0], ...
                               'Units', 'pixels', ...
                               'Position', [205, 268, 150, 25]);
    
    % Информация
    uicontrol('Parent', tab1, ...
              'Style', 'text', ...
              'String', '──────────────────────────────', ...
              'FontSize', 10, ...
              'Units', 'pixels', ...
              'Position', [15, 248, 380, 15]);
    
    uicontrol('Parent', tab1, ...
              'Style', 'text', ...
              'String', 'Информация:', ...
              'FontSize', 10, ...
              'FontWeight', 'bold', ...
              'Units', 'pixels', ...
              'Position', [15, 220, 380, 22]);
    
    infoText = uicontrol('Parent', tab1, ...
                         'Style', 'text', ...
                         'String', sprintf('Точек: 0\nПоследняя: -\nЦвет: -\nТип: -\nГруппа: %s', mixedGroups{1}), ...
                         'FontSize', 9, ...
                         'HorizontalAlignment', 'left', ...
                         'Units', 'pixels', ...
                         'Position', [25, 135, 370, 80]);
    
% ========== ВКЛАДКА 2: ЗАЩИТНИКИ ==========
tab2 = uitab('Parent', tabGroup, 'Title', 'Защитники');

% Выбор типа защитника
uicontrol('Parent', tab2, ...
          'Style', 'text', ...
          'String', 'Добавить защитника:', ...
          'FontSize', 11, ...
          'FontWeight', 'bold', ...
          'Units', 'pixels', ...
          'Position', [15, 460, 380, 25]);

uicontrol('Parent', tab2, ...
          'Style', 'text', ...
          'String', 'Тип:', ...
          'FontSize', 10, ...
          'HorizontalAlignment', 'left', ...
          'Units', 'pixels', ...
          'Position', [15, 430, 40, 20]);

defenderPopup = uicontrol('Parent', tab2, ...
                          'Style', 'popupmenu', ...
                          'String', defenderTypes(:,1), ...
                          'Units', 'pixels', ...
                          'Position', [60, 430, 220, 22], ...
                          'Callback', @(~,~) selectDefender());

% Поле для кастомного защитника
uicontrol('Parent', tab2, ...
          'Style', 'text', ...
          'String', 'custom:', ...
          'FontSize', 9, ...
          'HorizontalAlignment', 'left', ...
          'Units', 'pixels', ...
          'Position', [15, 400, 50, 18]);

customDefenderEdit = uicontrol('Parent', tab2, ...
                               'Style', 'edit', ...
                               'String', '', ...
                               'Units', 'pixels', ...
                               'Position', [65, 400, 215, 22], ...
                               'Callback', @(~,~) updateCustomDefender());

uicontrol('Parent', tab2, ...
          'Style', 'text', ...
          'String', 'Кол-во:', ...
          'FontSize', 10, ...
          'HorizontalAlignment', 'left', ...
          'Units', 'pixels', ...
          'Position', [290, 430, 50, 20]);

defenderCountEdit = uicontrol('Parent', tab2, ...
                              'Style', 'edit', ...
                              'String', '2', ...
                              'Units', 'pixels', ...
                              'Position', [340, 430, 50, 22], ...
                              'Callback', @(~,~) updateDefenderCount());

% Кнопка добавления (сдвинута вниз)
uicontrol('Parent', tab2, ...
          'Style', 'pushbutton', ...
          'String', '+ Добавить в список', ...
          'FontSize', 10, ...
          'FontWeight', 'bold', ...
          'Units', 'pixels', ...
          'Position', [15, 360, 180, 30], ...
          'Callback', @(~,~) addDefender());

% Кнопка удаления (сдвинута вниз)
uicontrol('Parent', tab2, ...
          'Style', 'pushbutton', ...
          'String', 'Удалить выбранного', ...
          'FontSize', 10, ...
          'FontWeight', 'bold', ...
          'Units', 'pixels', ...
          'Position', [210, 360, 180, 30], ...
          'Callback', @(~,~) removeDefender());

% Список защитников (сдвинут вниз)
uicontrol('Parent', tab2, ...
          'Style', 'text', ...
          'String', 'Состав защиты:', ...
          'FontSize', 11, ...
          'FontWeight', 'bold', ...
          'HorizontalAlignment', 'left', ...
          'Units', 'pixels', ...
          'Position', [15, 320, 150, 25]);

defenderListBox = uicontrol('Parent', tab2, ...
                            'Style', 'listbox', ...
                            'String', {'2 x Default', '1 x Berserker'}, ...
                            'Units', 'pixels', ...
                            'Position', [15, 165, 380, 150], ...
                            'Max', 2);
    
    % ========== ВКЛАДКА 3: СИММЕТРИЯ ==========
    tab3 = uitab('Parent', tabGroup, 'Title', 'Симметрия');
    
    uicontrol('Parent', tab3, ...
              'Style', 'text', ...
              'String', 'Осевая симметрия:', ...
              'FontSize', 11, ...
              'FontWeight', 'bold', ...
              'Units', 'pixels', ...
              'Position', [15, 460, 380, 25]);
    
    symXCheck = uicontrol('Parent', tab3, ...
                         'Style', 'checkbox', ...
                         'String', 'По оси X (x → mapSize-x)', ...
                         'FontSize', 10, ...
                         'Units', 'pixels', ...
                         'Value', 0, ...
                         'Position', [25, 425, 200, 25], ...
                         'Callback', @(~,~) toggleSymX());
    
    symYCheck = uicontrol('Parent', tab3, ...
                         'Style', 'checkbox', ...
                         'String', 'По оси Y (y → mapSize-y)', ...
                         'FontSize', 10, ...
                         'Units', 'pixels', ...
                         'Value', 0, ...
                         'Position', [25, 390, 200, 25], ...
                         'Callback', @(~,~) toggleSymY());
    
    symDiag1Check = uicontrol('Parent', tab3, ...
                             'Style', 'checkbox', ...
                             'String', 'По диагонали (x ↔ y)', ...
                             'FontSize', 10, ...
                             'Units', 'pixels', ...
                             'Value', 0, ...
                             'Position', [25, 355, 200, 25], ...
                             'Callback', @(~,~) toggleSymDiag1());
    
    symDiag2Check = uicontrol('Parent', tab3, ...
                             'Style', 'checkbox', ...
                             'String', 'По диагонали (x → mapSize-y)', ...
                             'FontSize', 10, ...
                             'Units', 'pixels', ...
                             'Value', 0, ...
                             'Position', [25, 320, 220, 25], ...
                             'Callback', @(~,~) toggleSymDiag2());

    stepSymCheck = uicontrol('Parent', tab3, ...
                             'Style', 'checkbox', ...
                             'String', 'Пошаговая симметрия (одна копия)', ...
                             'FontSize', 10, ...
                             'Units', 'pixels', ...
                             'Value', 0, ...
                             'Position', [25, 285, 250, 25], ...
                             'Callback', @(~,~) toggleStepSymmetry());
    
    % Разделительная линия
    uicontrol('Parent', tab3, ...
              'Style', 'text', ...
              'String', '──────────────────────────────', ...
              'FontSize', 10, ...
              'Units', 'pixels', ...
              'Position', [15, 270, 380, 15]);
    
    % Вращательная симметрия
    uicontrol('Parent', tab3, ...
              'Style', 'text', ...
              'String', 'Вращательная симметрия:', ...
              'FontSize', 11, ...
              'FontWeight', 'bold', ...
              'Units', 'pixels', ...
              'Position', [15, 240, 380, 25]);
    
    rotSymCheck = uicontrol('Parent', tab3, ...
                           'Style', 'checkbox', ...
                           'String', 'Включить вращательную симметрию', ...
                           'FontSize', 10, ...
                           'Units', 'pixels', ...
                           'Value', 0, ...
                           'Position', [25, 210, 200, 25], ...
                           'Callback', @(~,~) toggleRotationSymmetry());
    
    uicontrol('Parent', tab3, ...
              'Style', 'text', ...
              'String', 'Количество игроков:', ...
              'FontSize', 10, ...
              'Units', 'pixels', ...
              'Position', [25, 175, 130, 20]);
    
    playerCountPopup = uicontrol('Parent', tab3, ...
                                'Style', 'popupmenu', ...
                                'String', {'2', '3', '4', '5', '6', '7', '8'}, ...
                                'Units', 'pixels', ...
                                'Position', [160, 175, 60, 22], ...
                                'Value', 1, ...
                                'Callback', @(~,~) updatePlayerCount());
    
    % Статус симметрии
    uicontrol('Parent', tab3, ...
              'Style', 'text', ...
              'String', 'Статус:', ...
              'FontSize', 11, ...
              'FontWeight', 'bold', ...
              'Units', 'pixels', ...
              'Position', [15, 130, 380, 25]);
    
    symStatusText = uicontrol('Parent', tab3, ...
                              'Style', 'text', ...
                              'String', 'Симметрия выключена', ...
                              'FontSize', 10, ...
                              'HorizontalAlignment', 'left', ...
                              'Units', 'pixels', ...
                              'Position', [25, 100, 350, 25], ...
                              'BackgroundColor', [0.95, 0.95, 0.95]);
    
    % ========== ВКЛАДКА 4: MIXED ГРУППЫ ==========
    tab4 = uitab('Parent', tabGroup, 'Title', 'Mixed группы');
    
    % Список групп
    uicontrol('Parent', tab4, ...
              'Style', 'text', ...
              'String', 'Список групп:', ...
              'FontSize', 11, ...
              'FontWeight', 'bold', ...
              'Units', 'pixels', ...
              'Position', [15, 460, 200, 25]);
    
    groupListBox = uicontrol('Parent', tab4, ...
                             'Style', 'listbox', ...
                             'String', mixedGroups, ...
                             'Units', 'pixels', ...
                             'Position', [15, 350, 380, 105], ...
                             'Value', currentGroupIndex, ...
                             'Callback', @(~,~) selectGroup());
    
    % Кнопка создания новой группы
    uicontrol('Parent', tab4, ...
              'Style', 'pushbutton', ...
              'String', '+ Создать группу', ...
              'FontSize', 10, ...
              'FontWeight', 'bold', ...
              'Units', 'pixels', ...
              'Position', [15, 310, 120, 30], ...
              'Callback', @(~,~) createGroup());
    
    % Кнопка переименования группы
    uicontrol('Parent', tab4, ...
              'Style', 'pushbutton', ...
              'String', 'Переименовать', ...
              'FontSize', 10, ...
              'FontWeight', 'bold', ...
              'Units', 'pixels', ...
              'Position', [145, 310, 120, 30], ...
              'Callback', @(~,~) renameGroup());
    
    % Кнопка удаления группы
    uicontrol('Parent', tab4, ...
              'Style', 'pushbutton', ...
              'String', 'Удалить группу', ...
              'FontSize', 10, ...
              'FontWeight', 'bold', ...
              'Units', 'pixels', ...
              'Position', [275, 310, 120, 30], ...
              'BackgroundColor', [1, 0.8, 0.8], ...
              'Callback', @(~,~) deleteGroup());
    
    % Информация о зданиях в группе
    uicontrol('Parent', tab4, ...
              'Style', 'text', ...
              'String', 'Здания в группе:', ...
              'FontSize', 11, ...
              'FontWeight', 'bold', ...
              'Units', 'pixels', ...
              'Position', [15, 270, 200, 25]);
    
    groupBuildingsList = uicontrol('Parent', tab4, ...
                                   'Style', 'listbox', ...
                                   'String', {'(нет зданий)'}, ...
                                   'Units', 'pixels', ...
                                   'Position', [15, 130, 380, 135], ...
                                   'Max', 2, ...
                                   'Callback', @(~,~) selectBuildingFromGroupList());
    
    % Кнопка удалить выделенное здание из группы
    uicontrol('Parent', tab4, ...
              'Style', 'pushbutton', ...
              'String', 'Удалить здание из группы', ...
              'FontSize', 9, ...
              'Units', 'pixels', ...
              'Position', [15, 95, 180, 25], ...
              'BackgroundColor', [1, 0.8, 0.8], ...
              'Callback', @(~,~) removeBuildingFromGroup());
    
    % Кнопка переместить здание в другую группу
    uicontrol('Parent', tab4, ...
              'Style', 'pushbutton', ...
              'String', 'Переместить в группу...', ...
              'FontSize', 9, ...
              'Units', 'pixels', ...
              'Position', [205, 95, 190, 25], ...
              'Callback', @(~,~) moveBuildingToGroup());
    
    % Информация о текущей группе
    groupInfoText = uicontrol('Parent', tab4, ...
                              'Style', 'text', ...
                              'String', sprintf('Активная группа: %s\nЗданий: 0', mixedGroups{currentGroupIndex}), ...
                              'FontSize', 10, ...
                              'HorizontalAlignment', 'left', ...
                              'Units', 'pixels', ...
                              'Position', [15, 40, 380, 50]);
    
    % ========== ВКЛАДКА 5: СТАРТОВЫЕ ТОЧКИ ==========
    tab5 = uitab('Parent', tabGroup, 'Title', 'Стартовые точки');
    
    % Настройки стартовых точек
    uicontrol('Parent', tab5, ...
              'Style', 'text', ...
              'String', 'Настройки стартовых точек:', ...
              'FontSize', 11, ...
              'FontWeight', 'bold', ...
              'Units', 'pixels', ...
              'Position', [15, 460, 380, 25]);
    
    % Группа для новых стартовых точек
    uicontrol('Parent', tab5, ...
              'Style', 'text', ...
              'String', 'Группа для новых точек:', ...
              'FontSize', 10, ...
              'Units', 'pixels', ...
              'Position', [25, 425, 150, 20]);
    
    newStartGroupPopup = uicontrol('Parent', tab5, ...
                                  'Style', 'popupmenu', ...
                                  'String', {'0', '1', '2', '3', '4', '5', '6', '7'}, ...
                                  'Units', 'pixels', ...
                                  'Position', [180, 425, 60, 22], ...
                                  'Value', 1, ...
                                  'Callback', @(~,~) updateNewStartGroup());
    
    % Кнопка добавления стартовой точки
    uicontrol('Parent', tab5, ...
              'Style', 'pushbutton', ...
              'String', 'Режим добавления стартовых точек', ...
              'FontSize', 10, ...
              'FontWeight', 'bold', ...
              'Units', 'pixels', ...
              'Position', [15, 380, 380, 30], ...
              'BackgroundColor', [0.7, 0.9, 1], ...
              'Callback', @(~,~) enableStartPointMode());
    
    % Список стартовых точек
    uicontrol('Parent', tab5, ...
              'Style', 'text', ...
              'String', 'Список стартовых точек:', ...
              'FontSize', 11, ...
              'FontWeight', 'bold', ...
              'Units', 'pixels', ...
              'Position', [15, 340, 200, 25]);
    
    startPointsList = uicontrol('Parent', tab5, ...
                               'Style', 'listbox', ...
                               'String', {'(нет стартовых точек)'}, ...
                               'Units', 'pixels', ...
                               'Position', [15, 200, 380, 135], ...
                               'Max', 2, ...
                               'Callback', @(~,~) selectStartPoint());
    
    % Панель редактирования группы
    uicontrol('Parent', tab5, ...
              'Style', 'text', ...
              'String', 'Изменить группу выбранной:', ...
              'FontSize', 10, ...
              'Units', 'pixels', ...
              'Position', [15, 170, 150, 20]);
    
    editGroupPopup = uicontrol('Parent', tab5, ...
                              'Style', 'popupmenu', ...
                              'String', {'0', '1', '2', '3', '4', '5', '6', '7'}, ...
                              'Units', 'pixels', ...
                              'Position', [170, 170, 60, 22], ...
                              'Value', 1, ...
                              'Callback', @(~,~) editStartPointGroup());
    
    % Кнопка удаления стартовой точки
    uicontrol('Parent', tab5, ...
              'Style', 'pushbutton', ...
              'String', 'Удалить выбранную', ...
              'FontSize', 10, ...
              'Units', 'pixels', ...
              'Position', [250, 170, 140, 25], ...
              'BackgroundColor', [1, 0.8, 0.8], ...
              'Callback', @(~,~) removeStartPoint());
    
    % Кнопка очистки всех стартовых точек
    uicontrol('Parent', tab5, ...
              'Style', 'pushbutton', ...
              'String', 'Очистить все', ...
              'FontSize', 10, ...
              'Units', 'pixels', ...
              'Position', [15, 135, 380, 25], ...
              'BackgroundColor', [1, 0.7, 0.7], ...
              'Callback', @(~,~) clearStartPoints());
    
    % Информация о стартовых точках
    startInfoText = uicontrol('Parent', tab5, ...
                             'Style', 'text', ...
                             'String', 'Стартовых точек: 0 (макс. 8)', ...
                             'FontSize', 10, ...
                             'HorizontalAlignment', 'left', ...
                             'Units', 'pixels', ...
                             'Position', [15, 100, 380, 25]);
    
    % ========== ВКЛАДКА 6: ПЕРЕМЕЩЕНИЕ ==========
    tab6 = uitab('Parent', tabGroup, 'Title', 'Перемещение');
    
    uicontrol('Parent', tab6, ...
              'Style', 'text', ...
              'String', 'Перемещение зданий:', ...
              'FontSize', 11, ...
              'FontWeight', 'bold', ...
              'Units', 'pixels', ...
              'Position', [15, 460, 380, 25]);
    
    uicontrol('Parent', tab6, ...
              'Style', 'text', ...
              'String', 'Выберите здание из списка или кликните на карту:', ...
              'FontSize', 10, ...
              'Units', 'pixels', ...
              'Position', [25, 430, 350, 20]);
    
    % Список всех зданий
    allBuildingsList = uicontrol('Parent', tab6, ...
                                'Style', 'listbox', ...
                                'String', {'(нет зданий)'}, ...
                                'Units', 'pixels', ...
                                'Position', [15, 280, 380, 145], ...
                                'Max', 1, ...
                                'Callback', @(~,~) selectBuildingFromAllList());
    
    % Кнопка "Выбрать на карте"
    uicontrol('Parent', tab6, ...
              'Style', 'pushbutton', ...
              'String', 'Выбрать здание на карте (клик)', ...
              'FontSize', 10, ...
              'FontWeight', 'bold', ...
              'Units', 'pixels', ...
              'Position', [15, 240, 380, 30], ...
              'BackgroundColor', [0.8, 0.9, 1], ...
              'Callback', @(~,~) enableSelectMode());
    
    % Кнопка "Начать перемещение"
    uicontrol('Parent', tab6, ...
              'Style', 'pushbutton', ...
              'String', 'Начать перемещение выбранного', ...
              'FontSize', 10, ...
              'FontWeight', 'bold', ...
              'Units', 'pixels', ...
              'Position', [15, 200, 380, 30], ...
              'BackgroundColor', [0.7, 1, 0.7], ...
              'Callback', @(~,~) startMoveMode());
    
    % Информация о выбранном здании
    moveInfoText = uicontrol('Parent', tab6, ...
                            'Style', 'text', ...
                            'String', 'Ничего не выбрано', ...
                            'FontSize', 10, ...
                            'HorizontalAlignment', 'left', ...
                            'Units', 'pixels', ...
                            'Position', [25, 160, 350, 30], ...
                            'BackgroundColor', [0.95, 0.95, 0.95]);
    
    % Кнопка отмены перемещения
    uicontrol('Parent', tab6, ...
              'Style', 'pushbutton', ...
              'String', 'Отменить перемещение', ...
              'FontSize', 10, ...
              'Units', 'pixels', ...
              'Position', [15, 120, 180, 25], ...
              'BackgroundColor', [1, 0.9, 0.7], ...
              'Callback', @(~,~) cancelMove());
    
    % Кнопка подтверждения перемещения
    uicontrol('Parent', tab6, ...
              'Style', 'pushbutton', ...
              'String', 'Подтвердить перемещение', ...
              'FontSize', 10, ...
              'FontWeight', 'bold', ...
              'Units', 'pixels', ...
              'Position', [205, 120, 190, 25], ...
              'BackgroundColor', [0.7, 1, 0.7], ...
              'Callback', @(~,~) confirmMove());
    
    % Статус перемещения
    moveStatusText = uicontrol('Parent', tab6, ...
                              'Style', 'text', ...
                              'String', 'Статус: ожидание', ...
                              'FontSize', 10, ...
                              'HorizontalAlignment', 'left', ...
                              'Units', 'pixels', ...
                              'Position', [25, 80, 350, 30]);
    
% ========== ВКЛАДКА 7: РЕСУРСЫ ==========
tab7 = uitab('Parent', tabGroup, 'Title', 'Ресурсы');

uicontrol('Parent', tab7, ...
          'Style', 'text', ...
          'String', 'Настройки ресурсов:', ...
          'FontSize', 11, ...
          'FontWeight', 'bold', ...
          'Units', 'pixels', ...
          'Position', [15, 490, 380, 25]);

% Название ресурса
uicontrol('Parent', tab7, ...
          'Style', 'text', ...
          'String', 'Название залежи:', ...
          'FontSize', 10, ...
          'Units', 'pixels', ...
          'Position', [25, 460, 100, 20]);

resourceNameEdit = uicontrol('Parent', tab7, ...
                            'Style', 'edit', ...
                            'String', 'New Patch', ...
                            'Units', 'pixels', ...
                            'Position', [130, 460, 120, 22], ...
                            'Callback', @(~,~) updateResourceName());

% Размер залежи (3-12)
uicontrol('Parent', tab7, ...
          'Style', 'text', ...
          'String', 'Размер (3-12):', ...
          'FontSize', 10, ...
          'Units', 'pixels', ...
          'Position', [25, 430, 80, 20]);

resourceSizePopup = uicontrol('Parent', tab7, ...
                             'Style', 'popupmenu', ...
                             'String', {'3', '4', '5', '6', '7', '8', '9', '10', '11', '12'}, ...
                             'Units', 'pixels', ...
                             'Position', [110, 430, 60, 22], ...
                             'Value', 2, ...
                             'Callback', @(~,~) updateResourceSize());

% Информация о размере и сборщиках
resourceInfoLabel = uicontrol('Parent', tab7, ...
                             'Style', 'text', ...
                             'String', 'Сборщиков: 4, файл: timonium_04.xml', ...
                             'FontSize', 9, ...
                             'HorizontalAlignment', 'left', ...
                             'Units', 'pixels', ...
                             'Position', [180, 433, 200, 20]);

% Разделитель
uicontrol('Parent', tab7, ...
          'Style', 'text', ...
          'String', '──────────────────────────────', ...
          'FontSize', 10, ...
          'Units', 'pixels', ...
          'Position', [15, 390, 380, 15]);  % y=390 вместо 400

% Управление группами ресурсов (заголовок)
uicontrol('Parent', tab7, ...
          'Style', 'text', ...
          'String', 'Группы ресурсов:', ...
          'FontSize', 11, ...
          'FontWeight', 'bold', ...
          'Units', 'pixels', ...
          'Position', [15, 365, 380, 25]);  % y=365 вместо 375

% Список групп ресурсов
resourceGroupListBox = uicontrol('Parent', tab7, ...
                                'Style', 'listbox', ...
                                'String', resourceGroups, ...
                                'Units', 'pixels', ...
                                'Position', [15, 240, 180, 110], ...  % y=240, высота 110
                                'Value', resourceCurrentGroupIndex, ...
                                'Callback', @(~,~) selectResourceGroup());

% Кнопка создания группы
uicontrol('Parent', tab7, ...
          'Style', 'pushbutton', ...
          'String', '+ Группа', ...
          'FontSize', 9, ...
          'Units', 'pixels', ...
          'Position', [15, 210, 85, 25], ...  % y=210 вместо 220
          'Callback', @(~,~) createResourceGroup());

% Кнопка удаления группы
uicontrol('Parent', tab7, ...
          'Style', 'pushbutton', ...
          'String', 'Удалить', ...
          'FontSize', 9, ...
          'Units', 'pixels', ...
          'Position', [110, 210, 85, 25], ...  % y=210
          'BackgroundColor', [1, 0.8, 0.8], ...
          'Callback', @(~,~) deleteResourceGroup());

% Залежи в группе (заголовок справа)
uicontrol('Parent', tab7, ...
          'Style', 'text', ...
          'String', 'Залежи в группе:', ...
          'FontSize', 10, ...
          'Units', 'pixels', ...
          'Position', [210, 365, 180, 20]);  % y=365 вместо 375

% Список залежей в группе
resourceListBox = uicontrol('Parent', tab7, ...
                           'Style', 'listbox', ...
                           'String', {'(нет залежей)'}, ...
                           'Units', 'pixels', ...
                           'Position', [210, 240, 180, 110], ...  % y=240, высота 110
                           'Max', 2);

% Кнопка режима размещения
uicontrol('Parent', tab7, ...
          'Style', 'pushbutton', ...
          'String', 'Режим размещения ресурсов', ...
          'FontSize', 10, ...
          'FontWeight', 'bold', ...
          'Units', 'pixels', ...
          'Position', [15, 175, 380, 30], ...  % y=175 вместо 185
          'BackgroundColor', [1, 0.8, 0.4], ...
          'Callback', @(~,~) toggleResourceMode());

% Статус режима размещения
resourceModeStatus = uicontrol('Parent', tab7, ...
                              'Style', 'text', ...
                              'String', 'Статус: ВЫКЛ', ...
                              'FontSize', 10, ...
                              'FontWeight', 'bold', ...
                              'ForegroundColor', [1, 0, 0], ...
                              'Units', 'pixels', ...
                              'Position', [205, 208, 150, 25]);  % y=178

% Кнопка удаления ресурса
uicontrol('Parent', tab7, ...
          'Style', 'pushbutton', ...
          'String', 'Удалить выбранный ресурс', ...
          'FontSize', 9, ...
          'Units', 'pixels', ...
          'Position', [15, 135, 180, 25], ...  % y=135 вместо 145
          'BackgroundColor', [1, 0.8, 0.8], ...
          'Callback', @(~,~) removeResource());

% Кнопка очистки ресурсов в группе
uicontrol('Parent', tab7, ...
          'Style', 'pushbutton', ...
          'String', 'Очистить группу', ...
          'FontSize', 9, ...
          'Units', 'pixels', ...
          'Position', [205, 135, 190, 25], ...  % y=135
          'BackgroundColor', [1, 0.7, 0.7], ...
          'Callback', @(~,~) clearResourcesInGroup());

% Информация
resourceInfoText = uicontrol('Parent', tab7, ...
                            'Style', 'text', ...
                            'String', 'Всего залежей: 0', ...
                            'FontSize', 10, ...
                            'HorizontalAlignment', 'left', ...
                            'Units', 'pixels', ...
                            'Position', [15, 105, 380, 25]);  % y=105 вместо 115
    
    % ========== КНОПКИ ДЕЙСТВИЙ ==========
    % Панель действий
    actionPanel = uipanel('Parent', fig, ...
                          'Units', 'pixels', ...
                          'Position', [630, 15, 420, 40], ...
                          'BorderType', 'none');
    
    % Список кнопок: {текст, цвет, callback}
    btnDefs = {
        'Сохранить проект', [0.8, 0.9, 1], @(~,~) saveProject();
        'Загрузить проект', [0.9, 0.9, 0.7], @(~,~) loadProject();
        'Загрузить .map',   [0.9, 0.9, 1], @(~,~) importMapFile();
        'Сохранить в .map', [0.7, 1, 0.7], @(~,~) exportToMapFile();
        'Экспорт в XML',    [0.7, 0.9, 1], @(~,~) exportToXML();
        'Очистить все',     [1, 0.8, 0.8], @(~,~) clearAll();
        'Удалить последнюю',[0.9, 0.9, 0.9], @(~,~) undoLast();
    };
    
    % Вычисляем ширину кнопок так, чтобы они поместились
    panelWidth = 420;
    numBtns = length(btnDefs);
    btnWidth = floor((panelWidth - (numBtns+1)*5) / numBtns); % отступы по 5 пикселей
    btnHeight = 30;
    yPos = 5;
    
    for i = 1:numBtns
        xPos = 5 + (i-1) * (btnWidth + 5);
        uicontrol('Parent', actionPanel, ...
                  'Style', 'pushbutton', ...
                  'String', btnDefs{i,1}, ...
                  'FontSize', 9, ...
                  'Units', 'pixels', ...
                  'Position', [xPos, yPos, btnWidth, btnHeight], ...
                  'BackgroundColor', btnDefs{i,2}, ...
                  'Callback', btnDefs{i,3});
    end
    
    % Статус бар
    statusBar = uicontrol('Parent', fig, ...
                          'Style', 'text', ...
                          'String', 'Готов к работе. Включите режим размещения для добавления зданий.', ...
                          'HorizontalAlignment', 'left', ...
                          'FontSize', 10, ...
                          'BackgroundColor', [0.95, 0.95, 0.95], ...
                          'Units', 'pixels', ...
                          'Position', [50, 15, 550, 25]);

    % ========== ВКЛАДКА 8: ВАРИАТИВНОСТЬ ==========
    tab8 = uitab('Parent', tabGroup, 'Title', 'Вариативность');
    
    % Вложенный tabgroup (уменьшенная высота, сдвинут вниз)
    innerTabGroup = uitabgroup('Parent', tab8, ...
                               'Units', 'pixels', ...
                               'Position', [5, 5, 400, 510]);
    
    % ---------- ПОДВКЛАДКА 1: Сложность ----------
    subTab1 = uitab('Parent', innerTabGroup, 'Title', 'Сложность');
    
    uicontrol('Parent', subTab1, 'Style', 'text', 'String', 'Варианты охраны по уровням сложности', ...
              'FontSize', 11, 'FontWeight', 'bold', ...
              'Units', 'pixels', 'Position', [10, 460, 370, 25]);
    
    % Панели для трёх уровней сложности (уменьшим высоту панели до 110)
    diffPanelHeight = 110;
    for lev = 1:3
        yPos = 20 + (lev-1)*(diffPanelHeight + 5);
        panel = uipanel('Parent', subTab1, 'Units', 'pixels', ...
                        'Position', [10, yPos, 370, diffPanelHeight], ...
                        'Title', ['Уровень: ' difficultyLevels{lev}], 'FontSize', 10);
        
        variantList(lev) = uicontrol('Parent', panel, 'Style', 'listbox', ...
                                     'String', {'(нет вариантов)'}, ...
                                     'Units', 'pixels', 'Position', [10, 10, 220, 60], ...
                                     'Value', 1, 'Max', 1, ...
                                     'Callback', @(src,~) selectVariant(lev, src));
        
        uicontrol('Parent', panel, 'Style', 'pushbutton', 'String', '+', ...
                  'Units', 'pixels', 'Position', [240, 55, 30, 25], ...
                  'TooltipString', 'Добавить вариант', ...
                  'Callback', @(~,~) addVariant(lev));
        uicontrol('Parent', panel, 'Style', 'pushbutton', 'String', '✎', ...
                  'Units', 'pixels', 'Position', [275, 55, 30, 25], ...
                  'TooltipString', 'Редактировать', ...
                  'Callback', @(~,~) editVariant(lev));
        uicontrol('Parent', panel, 'Style', 'pushbutton', 'String', '✕', ...
                  'Units', 'pixels', 'Position', [310, 55, 30, 25], ...
                  'TooltipString', 'Удалить', ...
                  'BackgroundColor', [1, 0.7, 0.7], ...
                  'Callback', @(~,~) deleteVariant(lev));
    end
    
    % ---------- ПОДВКЛАДКА 2: Города ----------
    subTab2 = uitab('Parent', innerTabGroup, 'Title', 'Города');
    
    uicontrol('Parent', subTab2, 'Style', 'text', 'String', 'Города (SmallCity)', ...
              'FontSize', 11, 'FontWeight', 'bold', ...
              'Units', 'pixels', 'Position', [10, 460, 370, 25]);
    
    cityPlaceBtn = uicontrol('Parent', subTab2, 'Style', 'pushbutton', ...
                             'String', 'Режим размещения городов', ...
                             'FontSize', 10, 'FontWeight', 'bold', ...
                             'Units', 'pixels', 'Position', [10, 425, 200, 30], ...
                             'BackgroundColor', [0.7, 0.9, 1], ...
                             'Callback', @(~,~) toggleCityPlaceMode());
    
    cityPlaceStatus = uicontrol('Parent', subTab2, 'Style', 'text', ...
                                'String', 'Статус: ВЫКЛ', ...
                                'FontSize', 10, 'FontWeight', 'bold', ...
                                'ForegroundColor', [1, 0, 0], ...
                                'Units', 'pixels', 'Position', [220, 430, 150, 22]);
    
    cityListBox = uicontrol('Parent', subTab2, 'Style', 'listbox', ...
                            'String', {'(нет городов)'}, ...
                            'Units', 'pixels', 'Position', [10, 280, 250, 140], ...
                            'Value', 1, 'Max', 2, 'Min', 0, ...  % множественный выбор
                            'Callback', @(~,~) selectCityFromList());
    
    uicontrol('Parent', subTab2, 'Style', 'pushbutton', 'String', 'Назначить охрану', ...
              'Units', 'pixels', 'Position', [270, 400, 110, 25], ...
              'Callback', @(~,~) assignCityDefenders());
    
    uicontrol('Parent', subTab2, 'Style', 'pushbutton', 'String', 'Удалить город', ...
              'Units', 'pixels', 'Position', [270, 370, 110, 25], ...
              'BackgroundColor', [1, 0.7, 0.7], ...
              'Callback', @(~,~) deleteCity());

    uicontrol('Parent', subTab2, 'Style', 'pushbutton', 'String', 'Объединить', ...
              'Units', 'pixels', 'Position', [270, 340, 110, 25], ...
              'BackgroundColor', [0.9, 0.9, 1], ...
              'Callback', @(~,~) mergeSelectedCities());
    
    cityInfoText = uicontrol('Parent', subTab2, 'Style', 'text', ...
                             'String', 'Городов: 0', ...
                             'FontSize', 10, ...
                             'HorizontalAlignment', 'left', ...
                             'Units', 'pixels', 'Position', [10, 250, 370, 22]);
    
    uicontrol('Parent', subTab2, 'Style', 'pushbutton', ...
              'String', 'Сгенерировать правила для городов', ...
              'FontSize', 10, 'FontWeight', 'bold', ...
              'Units', 'pixels', 'Position', [10, 210, 370, 30], ...
              'BackgroundColor', [0.7, 1, 0.7], ...
              'Callback', @(~,~) generateCityRules());
    
    % ---------- ПОДВКЛАДКА 3: Ресурсы (вариативность) ----------
    subTab3 = uitab('Parent', innerTabGroup, 'Title', 'Ресурсы');
    
    uicontrol('Parent', subTab3, 'Style', 'text', 'String', 'Ресурсные слоты (залежи тимония)', ...
              'FontSize', 11, 'FontWeight', 'bold', ...
              'Units', 'pixels', 'Position', [10, 460, 370, 25]);
    
    resSlotPlaceBtn = uicontrol('Parent', subTab3, 'Style', 'pushbutton', ...
                                'String', 'Режим размещения слотов', ...
                                'FontSize', 10, 'FontWeight', 'bold', ...
                                'Units', 'pixels', 'Position', [10, 425, 200, 30], ...
                                'BackgroundColor', [0.7, 0.9, 1], ...
                                'Callback', @(~,~) toggleResSlotPlaceMode());
    
    resSlotPlaceStatus = uicontrol('Parent', subTab3, 'Style', 'text', ...
                                   'String', 'Статус: ВЫКЛ', ...
                                   'FontSize', 10, 'FontWeight', 'bold', ...
                                   'ForegroundColor', [1, 0, 0], ...
                                   'Units', 'pixels', 'Position', [220, 430, 150, 22]);
    
    resSlotListBox = uicontrol('Parent', subTab3, 'Style', 'listbox', ...
                               'String', {'(нет слотов)'}, ...
                               'Units', 'pixels', 'Position', [10, 280, 250, 140], ...
                               'Value', 1, 'Max', 1, ...
                               'Callback', @(~,~) selectResSlotFromList());
    
    uicontrol('Parent', subTab3, 'Style', 'pushbutton', 'String', 'Выбрать размеры', ...
              'Units', 'pixels', 'Position', [270, 400, 110, 25], ...
              'Callback', @(~,~) assignResSlotSizes());
    
    uicontrol('Parent', subTab3, 'Style', 'pushbutton', 'String', 'Удалить слот', ...
              'Units', 'pixels', 'Position', [270, 370, 110, 25], ...
              'BackgroundColor', [1, 0.7, 0.7], ...
              'Callback', @(~,~) deleteResSlot());
    
    resSlotInfoText = uicontrol('Parent', subTab3, 'Style', 'text', ...
                                'String', 'Слотов: 0', ...
                                'FontSize', 10, ...
                                'HorizontalAlignment', 'left', ...
                                'Units', 'pixels', 'Position', [10, 250, 370, 22]);
    
    uicontrol('Parent', subTab3, 'Style', 'pushbutton', ...
              'String', 'Сгенерировать правила для ресурсов', ...
              'FontSize', 10, 'FontWeight', 'bold', ...
              'Units', 'pixels', 'Position', [10, 210, 370, 30], ...
              'BackgroundColor', [0.7, 1, 0.7], ...
              'Callback', @(~,~) generateResourceRules());

    % ---------- ПОДВКЛАДКА 4: Слоты малых зданий ----------
    subTab4 = uitab('Parent', innerTabGroup, 'Title', 'Слоты');
    
    uicontrol('Parent', subTab4, 'Style', 'text', 'String', 'Слоты малых зданий', ...
              'FontSize', 11, 'FontWeight', 'bold', ...
              'Units', 'pixels', 'Position', [10, 460, 370, 25]);
    
    % Кнопка включения режима размещения слотов
    slotPlaceBtn = uicontrol('Parent', subTab4, 'Style', 'pushbutton', ...
                             'String', 'Режим размещения слотов', ...
                             'FontSize', 10, 'FontWeight', 'bold', ...
                             'Units', 'pixels', 'Position', [10, 425, 200, 28], ...
                             'BackgroundColor', [0.7, 0.9, 1], ...
                             'Callback', @(~,~) toggleSlotPlaceMode());
    
    slotPlaceStatus = uicontrol('Parent', subTab4, 'Style', 'text', ...
                                'String', 'Статус: ВЫКЛ', ...
                                'FontSize', 10, 'FontWeight', 'bold', ...
                                'ForegroundColor', [1, 0, 0], ...
                                'Units', 'pixels', 'Position', [220, 428, 150, 22]);
    
    % Список слотов
    buildingSlotListBox = uicontrol('Parent', subTab4, 'Style', 'listbox', ...
                                    'String', {'(нет слотов)'}, ...
                                    'Units', 'pixels', 'Position', [10, 260, 180, 150], ...
                                    'Value', 1, 'Max', 1, ...
                                    'Callback', @(~,~) selectBuildingSlotFromList());
    
    % Кнопки управления слотами
    uicontrol('Parent', subTab4, 'Style', 'pushbutton', 'String', 'Назначить охрану', ...
              'Units', 'pixels', 'Position', [200, 380, 100, 25], ...
              'Callback', @(~,~) assignSlotDefenders());
    
    uicontrol('Parent', subTab4, 'Style', 'pushbutton', 'String', 'Удалить слот', ...
              'Units', 'pixels', 'Position', [200, 345, 100, 25], ...
              'BackgroundColor', [1, 0.7, 0.7], ...
              'Callback', @(~,~) deleteBuildingSlot());
    
    slotInfoTextH = uicontrol('Parent', subTab4, 'Style', 'text', 'String', 'Слотов: 0', ...
              'FontSize', 10, 'HorizontalAlignment', 'left', ...
              'Units', 'pixels', 'Position', [10, 230, 370, 22]);
    
    % --- Выбор типов зданий ---
    uicontrol('Parent', subTab4, 'Style', 'text', 'String', 'Типы зданий для ротации:', ...
              'FontSize', 10, 'FontWeight', 'bold', ...
              'Units', 'pixels', 'Position', [200, 310, 200, 20]);
    
    % Список доступных типов (множественный выбор)
    buildingTypeListBox = uicontrol('Parent', subTab4, 'Style', 'listbox', ...
                                    'String', buildingTypes(:,1), ...
                                    'Units', 'pixels', 'Position', [200, 170, 180, 135], ...
                                    'Max', 2, 'Min', 0, ...
                                    'Value', []);

    % Кастомный тип здания
    uicontrol('Parent', subTab4, 'Style', 'text', 'String', 'Custom:', ...
              'FontSize', 9, 'HorizontalAlignment', 'left', ...
              'Units', 'pixels', 'Position', [180, 115, 50, 18]);
    customBuildingEdit = uicontrol('Parent', subTab4, 'Style', 'edit', ...
                                   'String', '', ...
                                   'Units', 'pixels', 'Position', [230, 115, 130, 22]);
    uicontrol('Parent', subTab4, 'Style', 'pushbutton', 'String', '+', ...
              'Units', 'pixels', 'Position', [365, 115, 25, 22], ...
              'Callback', @(~,~) addCustomBuildingType());
    
    % Кнопка "Выбрать все" / "Снять все"
    uicontrol('Parent', subTab4, 'Style', 'pushbutton', 'String', 'Выбрать все', ...
              'Units', 'pixels', 'Position', [200, 140, 85, 25], ...
              'Callback', @(~,~) set(buildingTypeListBox, 'Value', 1:length(buildingTypes(:,1))));
    uicontrol('Parent', subTab4, 'Style', 'pushbutton', 'String', 'Снять все', ...
              'Units', 'pixels', 'Position', [290, 140, 85, 25], ...
              'Callback', @(~,~) set(buildingTypeListBox, 'Value', []));
    
    % Кнопка генерации правил для слотов
    uicontrol('Parent', subTab4, 'Style', 'pushbutton', ...
              'String', 'Сгенерировать правила для слотов', ...
              'FontSize', 10, 'FontWeight', 'bold', ...
              'Units', 'pixels', 'Position', [10, 80, 370, 30], ...
              'BackgroundColor', [0.7, 1, 0.7], ...
              'Callback', @(~,~) generateSlotRules());

    % ---------- ПОДВКЛАДКА 5: Unused starts ----------
    subTab5 = uitab('Parent', innerTabGroup, 'Title', 'Unused starts');
    
    uicontrol('Parent', subTab5, 'Style', 'text', 'String', 'Охрана для неиспользуемых стартовых позиций', ...
              'FontSize', 11, 'FontWeight', 'bold', ...
              'Units', 'pixels', 'Position', [10, 460, 370, 25]);
    
    uicontrol('Parent', subTab5, 'Style', 'text', 'String', 'Выберите вариант охраны для каждого уровня сложности:', ...
              'FontSize', 10, ...
              'Units', 'pixels', 'Position', [10, 430, 370, 25]);
    
    % Три выпадающих списка с кнопкой "Сохранить"
    unusedPopups = gobjects(1,3);
    for lev = 1:3
        uicontrol('Parent', subTab5, 'Style', 'text', 'String', difficultyLevels{lev}, ...
                  'Units', 'pixels', 'Position', [20, 400 - (lev-1)*40, 50, 20]);
        unusedPopups(lev) = uicontrol('Parent', subTab5, 'Style', 'popupmenu', ...
                                      'String', {'(не выбрано)'}, ...
                                      'Units', 'pixels', 'Position', [80, 400 - (lev-1)*40, 200, 22], ...
                                      'Callback', @(~,~) unusedDefenderChanged(lev));
    end
    
    uicontrol('Parent', subTab5, 'Style', 'pushbutton', 'String', 'Сохранить выбор', ...
              'Units', 'pixels', 'Position', [100, 260, 150, 30], ...
              'Callback', @(~,~) saveUnusedDefenders());
    
    unusedStatusText = uicontrol('Parent', subTab5, 'Style', 'text', 'String', 'Охрана не назначена', ...
                                  'FontSize', 10, 'HorizontalAlignment', 'left', ...
                                  'Units', 'pixels', 'Position', [10, 200, 370, 22]);
    
    % Инициализация списков вариантов
    updateUnusedPopups();

    % ========== ВЛОЖЕННЫЕ ФУНКЦИИ ==========
    
    function closeApp(~, ~)
        if ~isempty(points) || ~isempty(resourcePoints)
            choice = questdlg('Сохранить точки перед выходом?', ...
                             'Сохранение', ...
                             'Сохранить', 'Выйти без сохранения', 'Сохранить');
            if strcmp(choice, 'Сохранить')
                exportToXML();
            end
        end
        clearAll();
        delete(fig);
    end
    
% ========== ФУНКЦИИ ДЛЯ РЕСУРСОВ ==========

function updateResourceName()
    resourceName = get(resourceNameEdit, 'String');
end

function updateResourceSize()
    idx = get(resourceSizePopup, 'Value');
    sizes = [3, 4, 5, 6, 7, 8, 9, 10, 11, 12];
    resourceSize = sizes(idx);
    resourceGatherers = resourceSize;
    set(resourceInfoLabel, 'String', sprintf('Сборщиков: %d, файл: timonium_%02d.xml', resourceGatherers, resourceSize));
    set(statusBar, 'String', sprintf('Размер ресурса: %d, сборщиков: %d', resourceSize, resourceGatherers));
end

function selectResourceGroup()
    idx = get(resourceGroupListBox, 'Value');
    if idx <= length(resourceGroups)
        resourceCurrentGroupIndex = idx;
        updateResourceGroupDisplay();
        set(statusBar, 'String', sprintf('Выбрана группа ресурсов: %s', resourceGroups{resourceCurrentGroupIndex}));
    end
end

function createResourceGroup()
    prompt = {'Введите имя группы для ресурсов:'};
    dlgtitle = 'Создание группы ресурсов';
    dims = [1 35];
    definput = {'Resource_Group'};
    answer = inputdlg(prompt, dlgtitle, dims, definput);
    
    if ~isempty(answer) && ~isempty(answer{1})
        newName = answer{1};
        if any(strcmp(resourceGroups, newName))
            set(statusBar, 'String', sprintf('Группа "%s" уже существует!', newName));
            return;
        end
        resourceGroups{end+1} = newName;
        resourceGroupData{end+1} = [];
        resourceGroupNames{end+1} = resourceName;  % используем текущее имя залежи
        set(resourceGroupListBox, 'String', resourceGroups);
        set(resourceGroupListBox, 'Value', length(resourceGroups));
        resourceCurrentGroupIndex = length(resourceGroups);
        updateResourceGroupDisplay();
        set(statusBar, 'String', sprintf('Создана группа ресурсов: %s', newName));
    end
end

function deleteResourceGroup()
    idx = get(resourceGroupListBox, 'Value');
    if idx > length(resourceGroups)
        return;
    end
    
    if length(resourceGroups) <= 1
        set(statusBar, 'String', 'Нельзя удалить последнюю группу ресурсов!');
        return;
    end
    
    groupName = resourceGroups{idx};
    groupResCount = length(resourceGroupData{idx});
    
    if groupResCount > 0
        choice = questdlg(sprintf('Удалить группу "%s" и все %d залежей в ней?', groupName, groupResCount), ...
                         'Подтверждение', ...
                         'Да', 'Нет', 'Нет');
        if ~strcmp(choice, 'Да')
            return;
        end
        
        % Удаляем залежи из этой группы (с конца)
        resIndices = sort(resourceGroupData{idx}, 'descend');
        for i = 1:length(resIndices)
            removeResourceByIndex(resIndices(i));
        end
    end
    
    resourceGroups(idx) = [];
    resourceGroupData(idx) = [];
    resourceGroupNames(idx) = [];
    
    if resourceCurrentGroupIndex > length(resourceGroups)
        resourceCurrentGroupIndex = length(resourceGroups);
    end
    
    set(resourceGroupListBox, 'String', resourceGroups);
    set(resourceGroupListBox, 'Value', resourceCurrentGroupIndex);
    updateResourceGroupDisplay();
    set(statusBar, 'String', sprintf('Группа ресурсов "%s" удалена', groupName));
end

function toggleResourceMode()
    resourceMode = ~resourceMode;
    if resourceMode
        set(resourceModeStatus, 'String', 'Статус: ВКЛ', 'ForegroundColor', [0, 0.8, 0]);
        if placeMode
            placeMode = false;
            set(placeModeStatus, 'String', 'Статус: ВЫКЛ', 'ForegroundColor', [1, 0, 0]);
        end
        if startPointMode
            startPointMode = false;
        end
        if selectMode
            selectMode = false;
        end
        set(ax, 'ButtonDownFcn', @addResourcePoint);
        set(statusBar, 'String', sprintf('Режим размещения ресурсов включен. Группа: %s', resourceGroups{resourceCurrentGroupIndex}));
    else
        set(resourceModeStatus, 'String', 'Статус: ВЫКЛ', 'ForegroundColor', [1, 0, 0]);
        set(ax, 'ButtonDownFcn', []);
        set(statusBar, 'String', 'Режим размещения ресурсов выключен.');
    end
end

    function addResourcePoint(~, event)
    if ~resourceMode
        return;
    end
    
    clickX = event.IntersectionPoint(1);
    clickY = event.IntersectionPoint(2);
    
    if clickX < 0 || clickX > mapSize || clickY < 0 || clickY > mapSize
        return;
    end
    
    x = round(clickX);
    y = round(clickY);
    x = max(0, min(mapSize, x));
    y = max(0, min(mapSize, y));
    
    % Получаем размеры залежи для текущего resourceSize
    resourceData = getResourceData(resourceSize);
    pw = resourceData.patchWidth;   % ширина залежи
    ph = resourceData.patchHeight;  % высота залежи
    
    % Центр исходной залежи в редакторных координатах (не масштабированных)
    cx = x + pw / 2;
    cy = y + ph / 2;
    
    % Вспомогательная функция: добавить точку по центру
    function updated = addFromCenter(pts, cx_sym, cy_sym)
        newX = cx_sym - pw / 2;
        newY = cy_sym - ph / 2;
        newX = round(newX);
        newY = round(newY);
        if newX >= 0 && newX <= mapSize && newY >= 0 && newY <= mapSize
            updated = addUniqueResourceToList(pts, newX, newY);
        else
            updated = pts;
        end
    end
    
    uniquePoints = [];
    % Добавляем исходную точку (центр)
    uniquePoints = addFromCenter(uniquePoints, cx, cy);
    
    % ----- Пошаговая симметрия -----
    if stepSymmetryEnabled
        curCx = cx;
        curCy = cy;
        if symXEnabled
            curCx = mapSize - curCx;
        end
        if symYEnabled
            curCy = mapSize - curCy;
        end
        if symDiag1Enabled
            tmp = curCx;
            curCx = curCy;
            curCy = tmp;
        end
        if symDiag2Enabled
            tmp = curCx;
            curCx = mapSize - curCy;
            curCy = mapSize - tmp;
        end
        if ~(round(curCx) == round(cx) && round(curCy) == round(cy))
            uniquePoints = addFromCenter(uniquePoints, curCx, curCy);
        end
    else
        % ----- Обычные оси симметрии (все комбинации) -----
        axes = [symXEnabled, symYEnabled, symDiag1Enabled, symDiag2Enabled];
        for mask = 1:15
            valid = true;
            if bitand(mask, 1) && ~axes(1), valid = false; end
            if bitand(mask, 2) && ~axes(2), valid = false; end
            if bitand(mask, 4) && ~axes(3), valid = false; end
            if bitand(mask, 8) && ~axes(4), valid = false; end
            if ~valid
                continue;
            end
            
            curCx = cx;
            curCy = cy;
            if bitand(mask, 1)
                curCx = mapSize - curCx;
            end
            if bitand(mask, 2)
                curCy = mapSize - curCy;
            end
            if bitand(mask, 4)
                tmp = curCx;
                curCx = curCy;
                curCy = tmp;
            end
            if bitand(mask, 8)
                tmp = curCx;
                curCx = mapSize - curCy;
                curCy = mapSize - tmp;
            end
            if ~(round(curCx) == round(cx) && round(curCy) == round(cy))
                uniquePoints = addFromCenter(uniquePoints, curCx, curCy);
            end
        end
    end
    
    % ----- Вращательная симметрия -----
    if rotationSymmetryEnabled && playerCount >= 2
        angleStep = 2 * pi / playerCount;
        for k = 1:(playerCount - 1)
            rotAngle = k * angleStep;
            dx = cx - MAP_CENTER;
            dy = cy - MAP_CENTER;
            newDx = dx * cos(rotAngle) - dy * sin(rotAngle);
            newDy = dx * sin(rotAngle) + dy * cos(rotAngle);
            newCx = MAP_CENTER + newDx;
            newCy = MAP_CENTER + newDy;
            uniquePoints = addFromCenter(uniquePoints, newCx, newCy);
        end
    end
    
    % Добавляем все собранные уникальные точки
    for i = 1:size(uniquePoints, 1)
        addSingleResource(uniquePoints(i, 1), uniquePoints(i, 2));
    end
    
    set(ax, 'XLim', [0, mapSize], 'YLim', [0, mapSize]);
    set(ax, 'XLimMode', 'manual', 'YLimMode', 'manual');
end

function uniquePoints = addUniqueResourceToList(uniquePoints, x, y)
    if x < 0 || x > mapSize || y < 0 || y > mapSize
        return;
    end
    
    for i = 1:size(uniquePoints, 1)
        if uniquePoints(i, 1) == x && uniquePoints(i, 2) == y
            return;
        end
    end
    
    uniquePoints = [uniquePoints; x, y];
end

function addSingleResource(x, y)
    resourceCounter = resourceCounter + 1;
    resourcePoints = [resourcePoints; x, y, resourceSize, resourceGatherers, resourceCurrentGroupIndex];
    
    % Добавляем индекс в группу
    resourceGroupData{resourceCurrentGroupIndex} = [resourceGroupData{resourceCurrentGroupIndex}, resourceCounter];
    
    % Рисуем ресурс как желтый ромб
    h = plot(ax, x, y, 'd', ...
             'MarkerSize', 14, ...
             'MarkerFaceColor', [1, 0.8, 0], ...
             'MarkerEdgeColor', 'k', ...
             'LineWidth', 2, ...
             'Tag', sprintf('resource_%d', resourceCounter));
    resourceHandles = [resourceHandles, h];
    
    % Добавляем подпись с размером и группой
    t = text(ax, x + 3, y + 3, sprintf('R%d [%d]', resourceCounter, resourceSize), ...
             'FontSize', 7, ...
             'FontWeight', 'bold', ...
             'Color', [0.6, 0.4, 0], ...
             'Tag', sprintf('resource_text_%d', resourceCounter));
    resourceTextHandles = [resourceTextHandles, t];
    
    updateResourceGroupDisplay();
    updateResourceList();
    set(statusBar, 'String', sprintf('Добавлен ресурс #%d: (%d, %d) размер %d в группу "%s"', ...
                 resourceCounter, x, y, resourceSize, resourceGroups{resourceCurrentGroupIndex}));
end

function updateResourceGroupDisplay()
    if resourceCurrentGroupIndex <= length(resourceGroups)
        % Обновляем список залежей в текущей группе
        resIndices = resourceGroupData{resourceCurrentGroupIndex};
        if isempty(resIndices)
            set(resourceListBox, 'String', {'(нет залежей)'});
        else
            strings = {};
            for i = 1:length(resIndices)
                idx = resIndices(i);
                if idx <= size(resourcePoints, 1)
                    x = resourcePoints(idx, 1);
                    y = resourcePoints(idx, 2);
                    sizeVal = resourcePoints(idx, 3);
                    strings{i} = sprintf('#%d: (%d, %d) разм.%d', idx, x, y, sizeVal);
                end
            end
            set(resourceListBox, 'String', strings);
            curVal = get(resourceListBox, 'Value');
            nItems = length(get(resourceListBox, 'String'));
            if isempty(curVal) || any(curVal > nItems)
                set(resourceListBox, 'Value', max(1, nItems));
            end
        end
    end
end

function updateResourceList()
    % Считаем все залежи во всех группах
    totalRes = 0;
    for g = 1:length(resourceGroups)
        totalRes = totalRes + length(resourceGroupData{g});
    end
    set(resourceInfoText, 'String', sprintf('Всего залежей: %d', totalRes));
end

function removeResource()
    sel = get(resourceListBox, 'Value');
    resIndices = resourceGroupData{resourceCurrentGroupIndex};
    
    if isempty(sel) || sel < 1 || sel > length(resIndices)
        return;
    end
    
    globalIdx = resIndices(sel);
    removeResourceByIndex(globalIdx);
end

function removeResourceByIndex(globalIdx)
    if globalIdx < 1 || globalIdx > size(resourcePoints, 1)
        return;
    end
    
    % Удаляем визуальные элементы
    if globalIdx <= length(resourceHandles) && ishandle(resourceHandles(globalIdx))
        delete(resourceHandles(globalIdx));
    end
    if globalIdx <= length(resourceTextHandles) && ishandle(resourceTextHandles(globalIdx))
        delete(resourceTextHandles(globalIdx));
    end
    
    % Удаляем из группы
    groupIdx = resourcePoints(globalIdx, 5);
    if groupIdx <= length(resourceGroupData)
        found = find(resourceGroupData{groupIdx} == globalIdx);
        if ~isempty(found)
            resourceGroupData{groupIdx}(found) = [];
        end
    end
    
    % Корректируем индексы во всех группах
    for g = 1:length(resourceGroupData)
        for j = 1:length(resourceGroupData{g})
            if resourceGroupData{g}(j) > globalIdx
                resourceGroupData{g}(j) = resourceGroupData{g}(j) - 1;
            end
        end
    end
    
    % Удаляем из общего массива
    resourcePoints(globalIdx, :) = [];
    resourceHandles(globalIdx) = [];
    resourceTextHandles(globalIdx) = [];
    resourceCounter = resourceCounter - 1;
    
    updateResourceGroupDisplay();
    updateResourceList();
    set(statusBar, 'String', sprintf('Ресурс #%d удален. Осталось: %d', globalIdx, size(resourcePoints, 1)));
end

function clearResourcesInGroup()
    resIndices = resourceGroupData{resourceCurrentGroupIndex};
    if isempty(resIndices)
        set(statusBar, 'String', 'В группе нет залежей для очистки');
        return;
    end
    
    choice = questdlg(sprintf('Удалить все %d залежей из группы "%s"?', length(resIndices), resourceGroups{resourceCurrentGroupIndex}), ...
                     'Подтверждение', ...
                     'Да', 'Нет', 'Нет');
    if ~strcmp(choice, 'Да')
        return;
    end
    
    sortedIndices = sort(resIndices, 'descend');
    for i = 1:length(sortedIndices)
        removeResourceByIndex(sortedIndices(i));
    end
    
    updateResourceGroupDisplay();
    updateResourceList();
    set(statusBar, 'String', sprintf('Группа "%s" очищена', resourceGroups{resourceCurrentGroupIndex}));
end

function clearResources()
    % Удаляет ВСЕ залежи во всех группах (для кнопки "Очистить все")
    if resourceCounter == 0
        return;
    end
    
    choice = questdlg('Удалить ВСЕ залежи во всех группах?', 'Подтверждение', ...
                     'Да', 'Нет', 'Нет');
    if ~strcmp(choice, 'Да')
        return;
    end
    
    for i = resourceCounter:-1:1
        removeResourceByIndex(i);
    end
    
    set(statusBar, 'String', 'Все залежи удалены');
end
    
    % ========== ФУНКЦИИ ДЛЯ СВЯЗАННЫХ ТОЧЕК ==========
    
    function groupIdx = createSymmetryGroup(pointIndices)
        if isempty(symmetryGroups)
            groupIdx = 1;
        else
            groupIdx = length(symmetryGroups) + 1;
        end
        symmetryGroups{groupIdx} = sort(pointIndices);
        for idx = pointIndices
            if idx <= length(pointToGroup)
                pointToGroup(idx) = groupIdx;
            else
                pointToGroup(idx) = groupIdx;
            end
        end
    end
    
    function groupIdx = getSymmetryGroup(pointIdx)
        if pointIdx <= length(pointToGroup)
            groupIdx = pointToGroup(pointIdx);
        else
            groupIdx = 0;
        end
    end
    
    function indices = getSymmetryGroupIndices(pointIdx)
        groupIdx = getSymmetryGroup(pointIdx);
        if groupIdx > 0 && groupIdx <= length(symmetryGroups)
            indices = symmetryGroups{groupIdx};
        else
            indices = pointIdx;
        end
    end
    
    % ========== ФУНКЦИИ РЕЖИМА РАЗМЕЩЕНИЯ ==========
    
    function togglePlaceMode()
        placeMode = ~placeMode;
        if placeMode
            set(placeModeStatus, 'String', 'Статус: ВКЛ', 'ForegroundColor', [0, 0.8, 0]);
            set(ax, 'ButtonDownFcn', @addPoint);
            set(statusBar, 'String', 'Режим размещения включен. Кликните на карту для добавления здания.');
            if startPointMode
                startPointMode = false;
            end
            if selectMode
                selectMode = false;
            end
            if resourceMode
                resourceMode = false;
                set(resourceModeStatus, 'String', 'Статус: ВЫКЛ', 'ForegroundColor', [1, 0, 0]);
            end
        else
            set(placeModeStatus, 'String', 'Статус: ВЫКЛ', 'ForegroundColor', [1, 0, 0]);
            set(ax, 'ButtonDownFcn', []);
            set(statusBar, 'String', 'Режим размещения выключен.');
        end
    end
    
    % ========== ФУНКЦИИ ДЛЯ ПЕРЕМЕЩЕНИЯ ==========
    
    function selectBuildingFromGroupList()
        idx = get(groupListBox, 'Value');
        if idx > length(mixedGroups)
            return;
        end
        
        sel = get(groupBuildingsList, 'Value');
        if isempty(sel) || sel < 1
            return;
        end
        
        buildingIndices = groupBuildings{idx};
        if sel > length(buildingIndices)
            return;
        end
        
        selectedBuilding = buildingIndices(sel);
        updateMoveInfo();
        highlightBuilding(selectedBuilding);
        set(allBuildingsList, 'Value', selectedBuilding);
    end
    
    function selectBuildingFromAllList()
        sel = get(allBuildingsList, 'Value');
        if isempty(sel) || sel < 1 || sel > size(points, 1)
            return;
        end
        
        selectedBuilding = sel;
        updateMoveInfo();
        highlightBuilding(selectedBuilding);
        set(moveStatusText, 'String', sprintf('Статус: выбрано здание #%d', selectedBuilding));
    end
    
    function enableSelectMode()
        if isempty(points)
            set(statusBar, 'String', 'Нет зданий для выбора!');
            return;
        end
        selectMode = true;
        if placeMode
            placeMode = false;
            set(placeModeStatus, 'String', 'Статус: ВЫКЛ', 'ForegroundColor', [1, 0, 0]);
        end
        if resourceMode
            resourceMode = false;
            set(resourceModeStatus, 'String', 'Статус: ВЫКЛ', 'ForegroundColor', [1, 0, 0]);
        end
        set(statusBar, 'String', 'Режим выбора здания. Кликните на здание на карте.');
        set(moveStatusText, 'String', 'Статус: кликните на здание на карте');
        set(fig, 'WindowButtonDownFcn', @selectBuildingByClick);
    end
    
    function selectBuildingByClick(~, ~)
        if ~selectMode
            return;
        end
        
        clickPos = get(fig, 'CurrentPoint');
        
        axPos = get(ax, 'Position');
        xLim = get(ax, 'XLim');
        yLim = get(ax, 'YLim');
        
        if clickPos(1) < axPos(1) || clickPos(1) > axPos(1) + axPos(3) || ...
           clickPos(2) < axPos(2) || clickPos(2) > axPos(2) + axPos(4)
            return;
        end
        
        x = xLim(1) + (clickPos(1) - axPos(1)) / axPos(3) * (xLim(2) - xLim(1));
        y = yLim(1) + (clickPos(2) - axPos(2)) / axPos(4) * (yLim(2) - yLim(1));
        
        x = round(x);
        y = round(y);
        
        if x < 0 || x > mapSize || y < 0 || y > mapSize
            return;
        end
        
        minDist = inf;
        foundIdx = 0;
        for i = 1:size(points, 1)
            dx = points(i, 1) - x;
            dy = points(i, 2) - y;
            dist = sqrt(dx^2 + dy^2);
            if dist < minDist && dist <= 20
                minDist = dist;
                foundIdx = i;
            end
        end
        
        if foundIdx > 0
            selectedBuilding = foundIdx;
            updateMoveInfo();
            highlightBuilding(selectedBuilding);
            set(statusBar, 'String', sprintf('Выбрано здание #%d', selectedBuilding));
            set(moveStatusText, 'String', sprintf('Статус: выбрано здание #%d', selectedBuilding));
            selectMode = false;
            set(fig, 'WindowButtonDownFcn', []);
            
            updateAllBuildingsList();
            set(allBuildingsList, 'Value', selectedBuilding);
        else
            set(statusBar, 'String', 'Здание не найдено. Попробуйте еще раз.');
        end
    end
    
    function highlightBuilding(idx)
        for i = 1:length(pointHandles)
            if ishandle(pointHandles(i))
                set(pointHandles(i), 'MarkerEdgeColor', 'k', 'LineWidth', 1.5);
            end
        end
        
        if idx > 0 && idx <= length(pointHandles) && ishandle(pointHandles(idx))
            groupIndices = getSymmetryGroupIndices(idx);
            for i = groupIndices
                if i <= length(pointHandles) && ishandle(pointHandles(i))
                    set(pointHandles(i), 'MarkerEdgeColor', 'r', 'LineWidth', 3);
                end
            end
        end
    end
    
    function updateMoveInfo()
        if selectedBuilding > 0 && selectedBuilding <= size(points, 1)
            x = points(selectedBuilding, 1);
            y = points(selectedBuilding, 2);
            buildingInfo = buildingData{selectedBuilding};
            groupIndices = getSymmetryGroupIndices(selectedBuilding);
            if length(groupIndices) > 1
                set(moveInfoText, 'String', sprintf('Здание #%d: (%d, %d) %s [связано: %d]', ...
                              selectedBuilding, x, y, buildingInfo.buildingType, length(groupIndices)));
            else
                set(moveInfoText, 'String', sprintf('Здание #%d: (%d, %d) %s', ...
                              selectedBuilding, x, y, buildingInfo.buildingType));
            end
        else
            set(moveInfoText, 'String', 'Ничего не выбрано');
        end
    end
    
    function updateAllBuildingsList()
        if isempty(points)
            set(allBuildingsList, 'String', {'(нет зданий)'});
            return;
        end
        
        strings = {};
        for i = 1:size(points, 1)
            x = points(i, 1);
            y = points(i, 2);
            buildingInfo = buildingData{i};
            groupIndices = getSymmetryGroupIndices(i);
            if length(groupIndices) > 1
                strings{i} = sprintf('#%d: (%d, %d) %s [%d]', i, x, y, buildingInfo.buildingType, length(groupIndices));
            else
                strings{i} = sprintf('#%d: (%d, %d) %s', i, x, y, buildingInfo.buildingType);
            end
        end
        set(allBuildingsList, 'String', strings);
    end
    
    function startMoveMode()
        if selectedBuilding == 0
            set(statusBar, 'String', 'Сначала выберите здание!');
            set(moveStatusText, 'String', 'Статус: ошибка - здание не выбрано');
            return;
        end
        
        moveMode = true;
        moveTarget = selectedBuilding;
        set(statusBar, 'String', sprintf('Перемещение здания #%d. Кликните на новое место.', selectedBuilding));
        set(moveStatusText, 'String', sprintf('Статус: перемещение #%d - кликните на карту', selectedBuilding));
        if placeMode
            placeMode = false;
            set(placeModeStatus, 'String', 'Статус: ВЫКЛ', 'ForegroundColor', [1, 0, 0]);
        end
        if resourceMode
            resourceMode = false;
            set(resourceModeStatus, 'String', 'Статус: ВЫКЛ', 'ForegroundColor', [1, 0, 0]);
        end
        set(ax, 'ButtonDownFcn', @moveBuildingByClick);
    end
    
    function moveBuildingByClick(~, event)
        if ~moveMode
            return;
        end
        
        clickX = event.IntersectionPoint(1);
        clickY = event.IntersectionPoint(2);
        
        if clickX < 0 || clickX > mapSize || clickY < 0 || clickY > mapSize
            set(statusBar, 'String', 'Клик за пределами карты!');
            return;
        end
        
        newX = round(clickX);
        newY = round(clickY);
        newX = max(0, min(mapSize, newX));
        newY = max(0, min(mapSize, newY));
        
        groupIndices = getSymmetryGroupIndices(moveTarget);
        
        oldX = points(moveTarget, 1);
        oldY = points(moveTarget, 2);
        deltaX = newX - oldX;
        deltaY = newY - oldY;
        
        newPositions = [];
        for idx = groupIndices
            newPosX = points(idx, 1) + deltaX;
            newPosY = points(idx, 2) + deltaY;
            if newPosX < 0 || newPosX > mapSize || newPosY < 0 || newPosY > mapSize
                set(statusBar, 'String', 'Связанные точки выходят за пределы!');
                return;
            end
            newPositions = [newPositions; newPosX, newPosY];
        end
        
        for i = 1:size(newPositions, 1)
            nx = newPositions(i, 1);
            ny = newPositions(i, 2);
            for j = 1:size(points, 1)
                if ~any(groupIndices == j) && points(j, 1) == nx && points(j, 2) == ny
                    set(statusBar, 'String', sprintf('Место (%d, %d) занято!', nx, ny));
                    return;
                end
            end
        end
        
        for k = 1:length(groupIndices)
            idx = groupIndices(k);
            points(idx, 1) = points(idx, 1) + deltaX;
            points(idx, 2) = points(idx, 2) + deltaY;
            
            if ishandle(pointHandles(idx))
                set(pointHandles(idx), 'XData', points(idx, 1), 'YData', points(idx, 2));
            end
            if ishandle(textHandles(idx))
                set(textHandles(idx), 'Position', [points(idx, 1) + 2, points(idx, 2) + 2]);
            end
        end
        
        updateMoveInfo();
        updateAllBuildingsList();
        updateGroupBuildingsList();
        updateInfoText();
        
        set(statusBar, 'String', sprintf('Перемещено %d точек', length(groupIndices)));
        set(moveStatusText, 'String', sprintf('Статус: перемещено %d точек', length(groupIndices)));
        
        moveMode = false;
        set(ax, 'ButtonDownFcn', @addPoint);
        highlightBuilding(moveTarget);
    end
    
    function cancelMove()
        if moveMode
            moveMode = false;
            set(ax, 'ButtonDownFcn', @addPoint);
            set(statusBar, 'String', 'Перемещение отменено');
            set(moveStatusText, 'String', 'Статус: перемещение отменено');
        else
            set(statusBar, 'String', 'Нет активного перемещения');
        end
    end
    
    function confirmMove()
        if moveMode
            moveMode = false;
            set(ax, 'ButtonDownFcn', @addPoint);
            set(statusBar, 'String', 'Перемещение подтверждено');
            set(moveStatusText, 'String', 'Статус: перемещение подтверждено');
        else
            set(statusBar, 'String', 'Нет активного перемещения');
        end
    end
    
    % ========== ФУНКЦИИ ДЛЯ СТАРТОВЫХ ТОЧЕК ==========
    
    function updateNewStartGroup()
        idx = get(newStartGroupPopup, 'Value');
        startGroup = idx - 1;
        set(statusBar, 'String', sprintf('Группа для новых стартовых точек: %d', startGroup));
    end
    
    function selectStartPoint()
        sel = get(startPointsList, 'Value');
        if isempty(sel), return; end
        if ~isempty(sel) && sel >= 1 && sel <= size(startPoints, 1)
            selectedStartPoint = sel;
            currentGroup = startPoints(sel, 3);
            set(editGroupPopup, 'Value', currentGroup + 1);
            set(statusBar, 'String', sprintf('Выбрана стартовая точка #%d, группа %d', sel, currentGroup));
        end
    end
    
    function editStartPointGroup()
        if selectedStartPoint < 1 || selectedStartPoint > size(startPoints, 1)
            return;
        end
        
        idx = get(editGroupPopup, 'Value');
        newGroup = idx - 1;
        
        startPoints(selectedStartPoint, 3) = newGroup;
        
        if selectedStartPoint <= length(startTextHandles) && ishandle(startTextHandles(selectedStartPoint))
            x = startPoints(selectedStartPoint, 1);
            y = startPoints(selectedStartPoint, 2);
            set(startTextHandles(selectedStartPoint), 'String', sprintf('S%d G%d', selectedStartPoint, newGroup));
        end
        
        updateStartPointsList();
        set(statusBar, 'String', sprintf('Группа стартовой точки #%d изменена на %d', selectedStartPoint, newGroup));
    end
    
    function enableStartPointMode()
        if startCounter >= 8
            set(statusBar, 'String', 'Достигнут максимум (8) стартовых точек!');
            return;
        end
        startPointMode = true;
        if placeMode
            placeMode = false;
            set(placeModeStatus, 'String', 'Статус: ВЫКЛ', 'ForegroundColor', [1, 0, 0]);
        end
        if resourceMode
            resourceMode = false;
            set(resourceModeStatus, 'String', 'Статус: ВЫКЛ', 'ForegroundColor', [1, 0, 0]);
        end
        set(statusBar, 'String', 'Режим добавления стартовой точки. Кликните на карту.');
        set(ax, 'ButtonDownFcn', @addStartPointWithSymmetry);
    end
    
    function addStartPointWithSymmetry(~, event)
        if ~startPointMode
            return;
        end
        
        clickX = event.IntersectionPoint(1);
        clickY = event.IntersectionPoint(2);
        
        if clickX < 0 || clickX > mapSize || clickY < 0 || clickY > mapSize
            return;
        end
        
        x = round(clickX);
        y = round(clickY);
        x = max(0, min(mapSize, x));
        y = max(0, min(mapSize, y));
        
        uniqueStartPoints = [];
        uniqueStartPoints = addUniqueStartPointToList(uniqueStartPoints, x, y, startGroup);
        
        if stepSymmetryEnabled
            % Пошаговая симметрия: одна копия как композиция отражений
            curX = x; curY = y;
            if symXEnabled, curX = mapSize - curX; end
            if symYEnabled, curY = mapSize - curY; end
            if symDiag1Enabled, tmp = curX; curX = curY; curY = tmp; end
            if symDiag2Enabled, tmp = curX; curX = mapSize - curY; curY = mapSize - tmp; end
            if ~(curX == x && curY == y)
                uniqueStartPoints = addUniqueStartPointToList(uniqueStartPoints, curX, curY, startGroup);
            end
        else
            if symXEnabled
                uniqueStartPoints = addUniqueStartPointToList(uniqueStartPoints, mapSize - x, y, startGroup);
            end
            if symYEnabled
                uniqueStartPoints = addUniqueStartPointToList(uniqueStartPoints, x, mapSize - y, startGroup);
            end
            if symXEnabled && symYEnabled
                uniqueStartPoints = addUniqueStartPointToList(uniqueStartPoints, mapSize - x, mapSize - y, startGroup);
            end
            if symDiag1Enabled
                uniqueStartPoints = addUniqueStartPointToList(uniqueStartPoints, y, x, startGroup);
            end
            if symDiag2Enabled
                uniqueStartPoints = addUniqueStartPointToList(uniqueStartPoints, mapSize - y, mapSize - x, startGroup);
            end
            if symDiag1Enabled && symDiag2Enabled
                uniqueStartPoints = addUniqueStartPointToList(uniqueStartPoints, mapSize-x, mapSize-y, startGroup);
            end
            if symXEnabled && symYEnabled && symDiag1Enabled && symDiag2Enabled
                uniqueStartPoints = addUniqueStartPointToList(uniqueStartPoints, mapSize-y, x, startGroup);
                uniqueStartPoints = addUniqueStartPointToList(uniqueStartPoints, y, mapSize-x, startGroup);
            end
        end
        
        if rotationSymmetryEnabled && playerCount >= 2
            center = mapSize/2;
            dx = x - center;
            dy = y - center;
            angle = 2 * pi / playerCount;
            
            for k = 1:(playerCount - 1)
                rotAngle = k * angle;
                newDx = dx * cos(rotAngle) - dy * sin(rotAngle);
                newDy = dx * sin(rotAngle) + dy * cos(rotAngle);
                newX = round(center + newDx);
                newY = round(center + newDy);
                
                if newX >= 0 && newX <= mapSize && newY >= 0 && newY <= mapSize
                    uniqueStartPoints = addUniqueStartPointToList(uniqueStartPoints, newX, newY, startGroup);
                end
            end
        end
        
        for i = 1:size(uniqueStartPoints, 1)
            addSingleStartPoint(uniqueStartPoints(i, 1), uniqueStartPoints(i, 2), uniqueStartPoints(i, 3));
        end
        
        startPointMode = false;
        set(ax, 'ButtonDownFcn', @addPoint);
        set(statusBar, 'String', sprintf('Добавлено %d стартовых точек', size(uniqueStartPoints, 1)));
    end
    
    function uniquePoints = addUniqueStartPointToList(uniquePoints, x, y, group)
        if x < 0 || x > mapSize || y < 0 || y > mapSize
            return;
        end
        
        for i = 1:size(uniquePoints, 1)
            if uniquePoints(i, 1) == x && uniquePoints(i, 2) == y
                return;
            end
        end
        
        if startCounter + size(uniquePoints, 1) >= 8
            return;
        end
        
        uniquePoints = [uniquePoints; x, y, group];
    end
    
    function addSingleStartPoint(x, y, group)
        if startCounter >= 8
            return;
        end
        
        startCounter = startCounter + 1;
        startPoints = [startPoints; x, y, group];
        
        h = plot(ax, x, y, '^', ...
                 'MarkerSize', 14, ...
                 'MarkerFaceColor', [0, 0.8, 0], ...
                 'MarkerEdgeColor', 'k', ...
                 'LineWidth', 2, ...
                 'Tag', sprintf('start_%d', startCounter));
        startPointHandles = [startPointHandles, h];
        
        t = text(ax, x + 3, y + 3, sprintf('S%d G%d', startCounter, group), ...
                 'FontSize', 8, ...
                 'FontWeight', 'bold', ...
                 'Color', [0, 0.6, 0], ...
                 'Tag', sprintf('start_text_%d', startCounter));
        startTextHandles = [startTextHandles, t];
        
        updateStartPointsList();
    end
    
    function updateStartPointsList()
        if isempty(startPoints)
            set(startPointsList, 'String', {'(нет стартовых точек)'});
            set(startInfoText, 'String', 'Стартовых точек: 0 (макс. 8)');
            return;
        end
        
        strings = {};
        for i = 1:size(startPoints, 1)
            x = startPoints(i, 1);
            y = startPoints(i, 2);
            g = startPoints(i, 3);
            strings{i} = sprintf('#%d: (%d, %d) группа %d', i, x, y, g);
        end
        set(startPointsList, 'String', strings);
        set(startInfoText, 'String', sprintf('Стартовых точек: %d (макс. 8)', startCounter));
        
        if selectedStartPoint > size(startPoints, 1)
            selectedStartPoint = 0;
        end
        curVal = get(startPointsList, 'Value');
        if isempty(curVal) || any(curVal > size(startPoints,1))
            set(startPointsList, 'Value', max(1, size(startPoints,1)));
        end
    end
    
    function removeStartPoint()
        sel = get(startPointsList, 'Value');
        if isempty(sel) || sel < 1 || sel > size(startPoints, 1)
            return;
        end
        
        if sel <= length(startPointHandles) && ishandle(startPointHandles(sel))
            delete(startPointHandles(sel));
        end
        if sel <= length(startTextHandles) && ishandle(startTextHandles(sel))
            delete(startTextHandles(sel));
        end
        
        startPoints(sel, :) = [];
        startPointHandles(sel) = [];
        startTextHandles(sel) = [];
        startCounter = startCounter - 1;
        
        if selectedStartPoint == sel
            selectedStartPoint = 0;
        elseif selectedStartPoint > sel
            selectedStartPoint = selectedStartPoint - 1;
        end
        
        updateStartPointsList();
        set(statusBar, 'String', sprintf('Стартовая точка удалена. Осталось: %d', startCounter));
    end
    
    function clearStartPoints()
        if isempty(startPoints)
            set(statusBar, 'String', 'Нет стартовых точек для очистки');
            return;
        end
        
        choice = questdlg('Удалить все стартовые точки?', 'Подтверждение', ...
                         'Да', 'Нет', 'Нет');
        if ~strcmp(choice, 'Да')
            return;
        end
        
        for i = 1:length(startPointHandles)
            if ishandle(startPointHandles(i))
                delete(startPointHandles(i));
            end
        end
        for i = 1:length(startTextHandles)
            if ishandle(startTextHandles(i))
                delete(startTextHandles(i));
            end
        end
        
        startPoints = [];
        startPointHandles = [];
        startTextHandles = [];
        startCounter = 0;
        selectedStartPoint = 0;
        
        updateStartPointsList();
        set(statusBar, 'String', 'Все стартовые точки удалены');
    end
    
    % ========== ФУНКЦИИ ДЛЯ MIXED ГРУПП ==========
    
    function selectGroup()
        idx = get(groupListBox, 'Value');
        if idx <= length(mixedGroups)
            currentGroupIndex = idx;
            updateGroupInfo();
            updateGroupBuildingsList();
            updateInfoText();
            set(statusBar, 'String', sprintf('Выбрана группа: %s', mixedGroups{currentGroupIndex}));
        end
    end
    
    function createGroup()
        prompt = {'Введите имя новой группы:'};
        dlgtitle = 'Создание группы';
        dims = [1 35];
        definput = {'New_Group'};
        answer = inputdlg(prompt, dlgtitle, dims, definput);
        
        if ~isempty(answer) && ~isempty(answer{1})
            newName = answer{1};
            if any(strcmp(mixedGroups, newName))
                set(statusBar, 'String', sprintf('Группа "%s" уже существует!', newName));
                return;
            end
            mixedGroups{end+1} = newName;
            groupBuildings{end+1} = [];
            set(groupListBox, 'String', mixedGroups);
            set(groupListBox, 'Value', length(mixedGroups));
            currentGroupIndex = length(mixedGroups);
            updateGroupInfo();
            updateGroupBuildingsList();
            updateInfoText();
            set(statusBar, 'String', sprintf('Создана группа: %s', newName));
        end
    end
    
    function renameGroup()
        idx = get(groupListBox, 'Value');
        if idx > length(mixedGroups)
            return;
        end
        
        oldName = mixedGroups{idx};
        prompt = {'Введите новое имя группы:'};
        dlgtitle = 'Переименование группы';
        dims = [1 35];
        definput = {oldName};
        answer = inputdlg(prompt, dlgtitle, dims, definput);
        
        if ~isempty(answer) && ~isempty(answer{1})
            newName = answer{1};
            if any(strcmp(mixedGroups, newName)) && ~strcmp(newName, oldName)
                set(statusBar, 'String', sprintf('Группа "%s" уже существует!', newName));
                return;
            end
            mixedGroups{idx} = newName;
            set(groupListBox, 'String', mixedGroups);
            updateGroupInfo();
            updateInfoText();
            set(statusBar, 'String', sprintf('Группа переименована в: %s', newName));
        end
    end
    
    function deleteGroup()
        idx = get(groupListBox, 'Value');
        if idx > length(mixedGroups)
            return;
        end
        
        if length(mixedGroups) <= 1
            set(statusBar, 'String', 'Нельзя удалить последнюю группу!');
            return;
        end
        
        choice = questdlg(sprintf('Удалить группу "%s" и все её здания?', mixedGroups{idx}), ...
                         'Подтверждение', ...
                         'Да', 'Нет', 'Нет');
        if ~strcmp(choice, 'Да')
            return;
        end
        
        buildingIndices = groupBuildings{idx};
        for i = length(buildingIndices):-1:1
            removePointByIndex(buildingIndices(i));
        end
        
        mixedGroups(idx) = [];
        groupBuildings(idx) = [];
        
        if currentGroupIndex > length(mixedGroups)
            currentGroupIndex = length(mixedGroups);
        end
        
        set(groupListBox, 'String', mixedGroups);
        set(groupListBox, 'Value', currentGroupIndex);
        updateGroupInfo();
        updateGroupBuildingsList();
        updateInfoText();
        set(statusBar, 'String', 'Группа удалена');
    end
    
    function removeBuildingFromGroup()
        idx = get(groupListBox, 'Value');
        if idx > length(mixedGroups)
            return;
        end
        
        sel = get(groupBuildingsList, 'Value');
        if isempty(sel) || sel < 1
            return;
        end
        
        buildingIndices = groupBuildings{idx};
        if sel > length(buildingIndices)
            return;
        end
        
        pointIdx = buildingIndices(sel);
        removePointByIndex(pointIdx);
        updateGroupBuildingsList();
        updateGroupInfo();
        updateInfoText();
        updateAllBuildingsList();
        set(statusBar, 'String', sprintf('Здание #%d удалено из группы', pointIdx));
    end
    
    function moveBuildingToGroup()
        idx = get(groupListBox, 'Value');
        if idx > length(mixedGroups)
            return;
        end
        
        sel = get(groupBuildingsList, 'Value');
        if isempty(sel) || sel < 1
            return;
        end
        
        buildingIndices = groupBuildings{idx};
        if sel > length(buildingIndices)
            return;
        end
        
        pointIdx = buildingIndices(sel);
        
        otherGroups = mixedGroups;
        otherGroups(idx) = [];
        if isempty(otherGroups)
            set(statusBar, 'String', 'Нет других групп для перемещения');
            return;
        end
        
        [selGroup, ok] = listdlg('PromptString', 'Выберите целевую группу:', ...
                                 'SelectionMode', 'single', ...
                                 'ListString', otherGroups, ...
                                 'Name', 'Перемещение здания');
        
        if ~ok
            return;
        end
        
        targetGroupName = otherGroups{selGroup};
        targetIdx = find(strcmp(mixedGroups, targetGroupName));
        
        if isempty(targetIdx)
            return;
        end
        
        groupBuildings{idx}(sel) = [];
        groupBuildings{targetIdx} = sort([groupBuildings{targetIdx}, pointIdx]);
        
        updateGroupBuildingsList();
        updateGroupInfo();
        updateInfoText();
        set(statusBar, 'String', sprintf('Здание #%d перемещено в группу "%s"', pointIdx, targetGroupName));
    end
    
    function updateGroupInfo()
        if currentGroupIndex <= length(mixedGroups)
            groupName = mixedGroups{currentGroupIndex};
            numBuildings = length(groupBuildings{currentGroupIndex});
            set(groupInfoText, 'String', sprintf('Активная группа: %s\nЗданий: %d', groupName, numBuildings));
            updateInfoText();
        end
    end
    
    function updateGroupBuildingsList()
        if currentGroupIndex <= length(mixedGroups)
            buildingIndices = groupBuildings{currentGroupIndex};
            if isempty(buildingIndices)
                set(groupBuildingsList, 'String', {'(нет зданий)'});
            else
                strings = {};
                for i = 1:length(buildingIndices)
                    idx = buildingIndices(i);
                    if idx <= size(points, 1)
                        x = points(idx, 1);
                        y = points(idx, 2);
                        buildingInfo = buildingData{idx};
                        strings{i} = sprintf('#%d: (%d, %d) %s', idx, x, y, buildingInfo.buildingType);
                    end
                end
                set(groupBuildingsList, 'String', strings);
                curVal = get(groupBuildingsList, 'Value');
                nItems = length(get(groupBuildingsList, 'String'));
                if isempty(curVal) || any(curVal > nItems)
                    set(groupBuildingsList, 'Value', max(1, nItems));
                end
            end
        end
    end
    
    function updateInfoText()
        if currentGroupIndex <= length(mixedGroups)
            groupName = mixedGroups{currentGroupIndex};
            numBuildings = length(groupBuildings{currentGroupIndex});
            set(infoText, 'String', sprintf('Точек: %d\nПоследняя: -\nЦвет: -\nТип: -\nГруппа: %s (%d зд.)', ...
                         pointCounter, groupName, numBuildings));
        end
    end
    
    function addPointToGroup(pointIdx)
        if currentGroupIndex <= length(mixedGroups)
            groupBuildings{currentGroupIndex} = sort([groupBuildings{currentGroupIndex}, pointIdx]);
            updateGroupBuildingsList();
            updateGroupInfo();
            updateInfoText();
            updateAllBuildingsList();
        end
    end
    
    function removePointByIndex(pointIdx)
        groupIdx = getSymmetryGroup(pointIdx);
        if groupIdx > 0 && groupIdx <= length(symmetryGroups)
            groupIndices = symmetryGroups{groupIdx};
            for idx = groupIndices
                if idx <= length(pointHandles) && ishandle(pointHandles(idx))
                    delete(pointHandles(idx));
                end
                if idx <= length(textHandles) && ishandle(textHandles(idx))
                    delete(textHandles(idx));
                end
                for g = 1:length(groupBuildings)
                    foundIdx = find(groupBuildings{g} == idx);
                    if ~isempty(foundIdx)
                        groupBuildings{g}(foundIdx) = [];
                    end
                end
            end
            sortedIndices = sort(groupIndices, 'descend');
            for i = 1:length(sortedIndices)
                idx = sortedIndices(i);
                points(idx, :) = [];
                buildingData(idx) = [];
                pointHandles(idx) = [];
                textHandles(idx) = [];
                pointToGroup(idx) = 0;
                pointCounter = pointCounter - 1;
                for g = 1:length(groupBuildings)
                    for j = 1:length(groupBuildings{g})
                        if groupBuildings{g}(j) > idx
                            groupBuildings{g}(j) = groupBuildings{g}(j) - 1;
                        end
                    end
                end
                lastAddedPoints(lastAddedPoints == idx) = [];
                for j = 1:length(lastAddedPoints)
                    if lastAddedPoints(j) > idx
                        lastAddedPoints(j) = lastAddedPoints(j) - 1;
                    end
                end
            end
            symmetryGroups(groupIdx) = [];
            for i = 1:length(pointToGroup)
                if pointToGroup(i) > groupIdx
                    pointToGroup(i) = pointToGroup(i) - 1;
                end
            end
        else
            if pointIdx <= length(pointHandles) && ishandle(pointHandles(pointIdx))
                delete(pointHandles(pointIdx));
            end
            if pointIdx <= length(textHandles) && ishandle(textHandles(pointIdx))
                delete(textHandles(pointIdx));
            end
            for g = 1:length(groupBuildings)
                foundIdx = find(groupBuildings{g} == pointIdx);
                if ~isempty(foundIdx)
                    groupBuildings{g}(foundIdx) = [];
                end
            end
            points(pointIdx, :) = [];
            buildingData(pointIdx) = [];
            pointHandles(pointIdx) = [];
            textHandles(pointIdx) = [];
            pointToGroup(pointIdx) = 0;
            pointCounter = pointCounter - 1;
            for g = 1:length(groupBuildings)
                for j = 1:length(groupBuildings{g})
                    if groupBuildings{g}(j) > pointIdx
                        groupBuildings{g}(j) = groupBuildings{g}(j) - 1;
                    end
                end
            end
            lastAddedPoints(lastAddedPoints == pointIdx) = [];
            for j = 1:length(lastAddedPoints)
                if lastAddedPoints(j) > pointIdx
                    lastAddedPoints(j) = lastAddedPoints(j) - 1;
                end
            end
        end
        
        updateAllBuildingsList();
    end
    
    % ========== ОСТАЛЬНЫЕ ФУНКЦИИ ==========
    
    function selectBuilding()
        idx = get(buildingPopup, 'Value');
        if idx <= size(buildingTypes, 1)
            currentBuildingType = idx;
            set(customTypeEdit, 'Enable', 'off');
            set(statusBar, 'String', sprintf('Выбран тип: %s', buildingTypes{currentBuildingType, 1}));
        else
            currentBuildingType = idx;  % сохраняем, чтобы знать, что выбран custom
            set(customTypeEdit, 'Enable', 'on');
            if isempty(get(customTypeEdit, 'String'))
                set(customTypeEdit, 'String', 'MyCustomBuilding');
            end
            customBuildingType = get(customTypeEdit, 'String');
            set(statusBar, 'String', sprintf('Свой тип: %s', customBuildingType));
        end
    end

    function updateCustomType()
        customBuildingType = get(customTypeEdit, 'String');
        set(statusBar, 'String', sprintf('Свой тип: %s', customBuildingType));
    end
    
    function updateBuildingName()
        currentBuildingName = get(buildingNameEdit, 'String');
    end
    
    function selectDefender()
        currentDefenderType = get(defenderPopup, 'Value');
        set(statusBar, 'String', sprintf('Выбран защитник: %s', defenderTypes{currentDefenderType, 1}));
    end
    
    function updateDefenderCount()
        count = str2double(get(defenderCountEdit, 'String'));
        if isnan(count) || count < 1
            count = 1;
            set(defenderCountEdit, 'String', '1');
        end
        currentDefenderCount = round(count);
    end
    
    function addDefender()
        count = currentDefenderCount;
        if ~isempty(customDefenderName)
            defType = customDefenderName;
        else
            defType = defenderTypes{currentDefenderType, 1};
        end
        
        defenderList{end+1} = sprintf('%d x %s', count, defType);
        set(defenderListBox, 'String', defenderList);
        set(customDefenderEdit, 'String', '');
        customDefenderName = '';
    end
    
    function removeDefender()
        if isempty(defenderList)
            return;
        end
        sel = get(defenderListBox, 'Value');
        if sel <= length(defenderList)
            defenderList(sel) = [];
            if sel > length(defenderList)
                sel = length(defenderList);
            end
            set(defenderListBox, 'String', defenderList, 'Value', sel);
            set(statusBar, 'String', 'Защитник удален из списка');
        end
    end
    
    function selectColor(src)
        idx = get(src, 'UserData');
        currentColor = idx;
        
        for i = 1:8
            if i == currentColor
                set(colorButtons(i), 'BackgroundColor', colors(i,:) * 0.7);
            else
                set(colorButtons(i), 'BackgroundColor', colors(i,:));
            end
        end
        
        set(statusBar, 'String', sprintf('Выбран цвет: %s', colorNames{currentColor}));
    end
    
    function updatePlayerCount()
        values = get(playerCountPopup, 'String');
        idx = get(playerCountPopup, 'Value');
        playerCount = str2double(values{idx});
        set(statusBar, 'String', sprintf('Количество игроков: %d', playerCount));
        updateSymmetryStatus();
    end
    
    function toggleRotationSymmetry()
        rotationSymmetryEnabled = get(rotSymCheck, 'Value');
        updateSymmetryStatus();
    end

    function addPoint(~, event)
        if ~placeMode
            set(statusBar, 'String', 'Включите режим размещения на вкладке "Цвет и здание"');
            return;
        end
        
        clickX = event.IntersectionPoint(1);
        clickY = event.IntersectionPoint(2);
        
        if clickX < 0 || clickX > mapSize || clickY < 0 || clickY > mapSize
            return;
        end
        
        x = round(clickX);
        y = round(clickY);
        x = max(0, min(mapSize, x));
        y = max(0, min(mapSize, y));
        
        buildingInfo = struct();
        if currentBuildingType <= size(buildingTypes, 1)
            buildingInfo.buildingType = buildingTypes{currentBuildingType, 1};
        else
            buildingInfo.buildingType = customBuildingType;
            if isempty(buildingInfo.buildingType)
                buildingInfo.buildingType = 'CustomBuilding';
            end
        end
        buildingInfo.buildingName = currentBuildingName;
        buildingInfo.defenders = defenderList;
        
        uniquePoints = [];
        uniquePoints = addUniquePointToList(uniquePoints, x, y);
        
        uniquePoints = [];
        uniquePoints = addUniquePointToList(uniquePoints, x, y);
        if stepSymmetryEnabled
            % Пошаговая симметрия: применяем все включённые оси последовательно
            curX = x; curY = y;
            if symXEnabled
                curX = mapSize - curX;
            end
            if symYEnabled
                curY = mapSize - curY;
            end
            if symDiag1Enabled
                tmp = curX;
                curX = curY;
                curY = tmp;
            end
            if symDiag2Enabled
                tmp = curX;
                curX = mapSize - curY;
                curY = mapSize - tmp;
            end
            if ~(curX == x && curY == y)
                uniquePoints = addUniquePointToList(uniquePoints, curX, curY);
            end
        else
            % Обычное поведение (существующий код без изменений)
            if symXEnabled
                symX = mapSize - x;
                uniquePoints = addUniquePointToList(uniquePoints, symX, y);
            end
            if symYEnabled
                symY = mapSize - y;
                uniquePoints = addUniquePointToList(uniquePoints, x, symY);
            end
            if symXEnabled && symYEnabled
                uniquePoints = addUniquePointToList(uniquePoints, mapSize - x, mapSize - y);
            end
            if symDiag1Enabled
                uniquePoints = addUniquePointToList(uniquePoints, y, x);
            end
            if symDiag2Enabled
                uniquePoints = addUniquePointToList(uniquePoints, mapSize - y, mapSize - x);
            end
            if symDiag1Enabled && symDiag2Enabled
                uniquePoints = addUniquePointToList(uniquePoints, mapSize - x, mapSize - y);
            end
            if symXEnabled && symYEnabled && symDiag1Enabled && symDiag2Enabled
                uniquePoints = addUniquePointToList(uniquePoints, mapSize - y, x);
                uniquePoints = addUniquePointToList(uniquePoints, y, mapSize - x);
            end
        end
        
        if rotationSymmetryEnabled && playerCount >= 2
            center = mapSize/2;
            dx = x - center;
            dy = y - center;
            angle = 2 * pi / playerCount;
            
            for k = 1:(playerCount - 1)
                rotAngle = k * angle;
                newDx = dx * cos(rotAngle) - dy * sin(rotAngle);
                newDy = dx * sin(rotAngle) + dy * cos(rotAngle);
                newX = round(center + newDx);
                newY = round(center + newDy);
                
                if newX >= 0 && newX <= mapSize && newY >= 0 && newY <= mapSize
                    uniquePoints = addUniquePointToList(uniquePoints, newX, newY);
                end
            end
        end
        
        newIndices = [];
        for i = 1:size(uniquePoints, 1)
            newIndices = [newIndices, pointCounter + i];
        end
        lastAddedPoints = newIndices;
        
        if length(newIndices) > 1
            createSymmetryGroup(newIndices);
        end
        
        for i = 1:size(uniquePoints, 1)
            addSinglePoint(uniquePoints(i, 1), uniquePoints(i, 2), currentColor, buildingInfo);
        end
        
        set(ax, 'XLim', [0, mapSize], 'YLim', [0, mapSize]);
        set(ax, 'XLimMode', 'manual', 'YLimMode', 'manual');
    end
    
    function uniquePoints = addUniquePointToList(uniquePoints, x, y)
        if x < 0 || x > mapSize || y < 0 || y > mapSize
            return;
        end
        
        for i = 1:size(uniquePoints, 1)
            if uniquePoints(i, 1) == x && uniquePoints(i, 2) == y
                return;
            end
        end
        
        uniquePoints = [uniquePoints; x, y];
    end
    
    function addSinglePoint(x, y, colorIdx, buildingInfo)
        pointCounter = pointCounter + 1;
        points = [points; x, y, colorIdx];
        buildingData{pointCounter} = buildingInfo;
        pointToGroup(pointCounter) = 0;
        
        h = plot(ax, x, y, 'o', ...
                 'MarkerSize', 12, ...
                 'MarkerFaceColor', colors(colorIdx, :), ...
                 'MarkerEdgeColor', 'k', ...
                 'LineWidth', 1.5, ...
                 'Tag', sprintf('point_%d', pointCounter));
        pointHandles = [pointHandles, h];
        
        t = text(ax, x + 2, y + 2, sprintf('%d', pointCounter), ...
                 'FontSize', 9, ...
                 'FontWeight', 'bold', ...
                 'Color', 'black', ...
                 'Tag', sprintf('text_%d', pointCounter));
        textHandles = [textHandles, t];
        
        addPointToGroup(pointCounter);
        updateAllBuildingsList();
        
        if currentGroupIndex <= length(mixedGroups)
            groupName = mixedGroups{currentGroupIndex};
            numBuildings = length(groupBuildings{currentGroupIndex});
            set(infoText, 'String', sprintf('Точек: %d\nПоследняя: (%d, %d)\nЦвет: %s\nТип: %s\nГруппа: %s (%d зд.)', ...
                         pointCounter, x, y, colorNames{colorIdx}, ...
                         buildingInfo.buildingType, groupName, numBuildings));
        end
        
        set(statusBar, 'String', sprintf('Добавлена точка #%d: (%d, %d) - %s в группу "%s"', ...
                     pointCounter, x, y, buildingInfo.buildingType, mixedGroups{currentGroupIndex}));
    end

    function clearAll()
    % Удаляем здания (точки)
    for i = 1:length(pointHandles)
        if ishandle(pointHandles(i)), delete(pointHandles(i)); end
    end
    for i = 1:length(textHandles)
        if ishandle(textHandles(i)), delete(textHandles(i)); end
    end
    points = [];
    buildingData = {};
    pointHandles = [];
    textHandles = [];
    pointCounter = 0;
    lastAddedPoints = [];
    symmetryGroups = {};
    pointToGroup = [];

    % Удаляем ресурсы (залежи)
    for i = resourceCounter:-1:1
        removeResourceByIndex(i);
    end

    % Удаляем стартовые точки
    for i = 1:length(startPointHandles)
        if ishandle(startPointHandles(i)), delete(startPointHandles(i)); end
    end
    for i = 1:length(startTextHandles)
        if ishandle(startTextHandles(i)), delete(startTextHandles(i)); end
    end
    startPoints = [];
    startPointHandles = [];
    startTextHandles = [];
    startCounter = 0;
    selectedStartPoint = 0;

    % Удаляем города (вариативность)
    for i = 1:cityCounter
        if ~isempty(cityHandles{i})
            for h = cityHandles{i}'
                if ishandle(h), delete(h); end
            end
        end
        if ~isempty(cityTextHandles{i})
            for t = cityTextHandles{i}'
                if ishandle(t), delete(t); end
            end
        end
    end
    cityPoints = {};
    cityHandles = {};
    cityTextHandles = {};
    cityDefenders = {};
    cityCounter = 0;
    selectedCity = 0;
    cityPlaceMode = false;

    % Удаляем слоты малых зданий
    for i = 1:buildingSlotCounter
        if ~isempty(buildingSlotHandles{i})
            for h = buildingSlotHandles{i}'
                if ishandle(h), delete(h); end
            end
        end
        if ~isempty(buildingSlotTextHandles{i})
            for t = buildingSlotTextHandles{i}'
                if ishandle(t), delete(t); end
            end
        end
    end
    buildingSlots = {};
    buildingSlotHandles = {};
    buildingSlotTextHandles = {};
    buildingSlotDefenders = {};
    buildingSlotCounter = 0;
    selectedBuildingSlot = 0;
    buildingSlotPlaceMode = false;
    availableBuildingTypes = {};
    customBuildingTypes = {};

    % Удаляем ресурсные слоты
    for i = 1:resourceSlotCounter
        if ~isempty(resourceSlotHandles{i})
            for h = resourceSlotHandles{i}'
                if ishandle(h), delete(h); end
            end
        end
        if ~isempty(resourceSlotTextHandles{i})
            for t = resourceSlotTextHandles{i}'
                if ishandle(t), delete(t); end
            end
        end
    end
    resourceSlotPoints = {};
    resourceSlotHandles = {};
    resourceSlotTextHandles = {};
    resourceSlotSizes = {};
    resourceSlotCounter = 0;
    selectedResourceSlot = 0;
    resourceSlotPlaceMode = false;

    % Очищаем Placement Rules
    placementRules = {};

    % Сбрасываем mixedGroups и groupBuildings (оставляем одну пустую группу по умолчанию)
    mixedGroups = {};
    groupBuildings = {};
    mixedGroups{1} = 'Mix_group_unique_name';
    groupBuildings{1} = [];
    currentGroupIndex = 1;
    updateGroupBuildingsList();
    updateInfoText();
    set(groupListBox, 'String', mixedGroups);
    set(groupListBox, 'Value', 1);

    % Сбрасываем параметры охраны и сложности
    difficultyDefenders = cell(1,3);
    for i = 1:3
        difficultyDefenders{i} = {};
    end
    for lev = 1:3
        refreshVariantList(lev);
    end
    updateUnusedPopups();

    unusedStartDefenders = zeros(1,3);
    updateUnusedStatus();

    % Обновляем интерфейс
    set(ax, 'XLim', [0, mapSize], 'YLim', [0, mapSize]);
    set(ax, 'XLimMode', 'manual', 'YLimMode', 'manual');
    updateGroupBuildingsList();
    updateGroupInfo();
    updateInfoText();
    updateAllBuildingsList();
    updateResourceList();
    updateStartPointsList();
    set(statusBar, 'String', 'Все данные удалены');
end

    function undoLast()
        if isempty(points) || isempty(lastAddedPoints)
            set(statusBar, 'String', 'Нет точек для удаления');
            return;
        end
        
        indicesToRemove = lastAddedPoints;
        sortedIndices = sort(indicesToRemove, 'descend');
        
        for idx = 1:length(sortedIndices)
            pointIdx = sortedIndices(idx);
            removePointByIndex(pointIdx);
        end
        
        lastAddedPoints = [];
        
        set(ax, 'XLim', [0, mapSize], 'YLim', [0, mapSize]);
        set(ax, 'XLimMode', 'manual', 'YLimMode', 'manual');
        
        updateGroupBuildingsList();
        updateGroupInfo();
        updateInfoText();
        updateAllBuildingsList();
        
        set(statusBar, 'String', sprintf('Удалено %d точек', length(sortedIndices)));
    end
    
    function exportToXML()
        [filename, pathname] = uiputfile('*.txt', 'Сохранить XML как');
        if isequal(filename, 0)
            return;
        end
        
        xmlContent = generateXML_all();
        
        fullpath = fullfile(pathname, filename);
        fid = fopen(fullpath, 'W', 'n', 'UTF-8');
        if fid == -1
            set(statusBar, 'String', 'Ошибка: не удалось создать файл');
            return;
        end
        
        fprintf(fid, '%s', xmlContent);
        fclose(fid);
        
        set(statusBar, 'String', sprintf('Экспортировано %d точек в %s', pointCounter, filename));
        msgbox(sprintf('Успешно экспортировано %d точек в файл:\n%s', pointCounter, fullpath), 'Экспорт завершен');
    end

    function importMapFile()
        [filename, pathname] = uigetfile('*.map', 'Выберите файл карты');
        if isequal(filename, 0)
            return;
        end
        fullpath = fullfile(pathname, filename);
        try
            txt = fileread(fullpath);
        catch
            set(statusBar, 'String', 'Ошибка чтения файла.');
            return;
        end
        
        % Извлечь map_xs (размер карты)
        xs = regexp(txt, 'map_xs="(\d+)"', 'tokens');
        if ~isempty(xs)
            newSize = str2double(xs{1}{1});
            if newSize >= 20 && newSize <= 128
                mapSize = newSize;
                MAP_CENTER = mapSize/2;
                set(mapSizeEdit, 'String', num2str(mapSize));
                % Обновить оси и линии симметрии
                set(ax, 'XLim', [0, mapSize], 'YLim', [0, mapSize]);
                set(ax, 'XTick', 0:16:mapSize, 'YTick', 0:16:mapSize);
                set(symLineX, 'XData', [mapSize/2, mapSize/2], 'YData', [0, mapSize]);
                set(symLineY, 'XData', [0, mapSize], 'YData', [mapSize/2, mapSize/2]);
                set(symLineDiag1, 'XData', [0, mapSize], 'YData', [0, mapSize]);
                set(symLineDiag2, 'XData', [0, mapSize], 'YData', [mapSize, 0]);
                % Обновить круг
                theta = linspace(0, 2*pi, 200);
                set(mapCircle, 'XData', mapSize/2 + (mapSize/2)*cos(theta), ...
                               'YData', mapSize/2 + (mapSize/2)*sin(theta));
                set(statusBar, 'String', sprintf('Размер карты установлен: %d', mapSize));
            end
        end
        
        % TODO: здесь можно будет парсить существующие MixedGroup и Placement Rules
        % чтобы автоматически подгрузить их в интерфейс (будет реализовано позже)
        
        set(statusBar, 'String', sprintf('Файл %s загружен. Размер карты: %d', filename, mapSize));
    end

    function exportToMapFile()
        % 1. Спрашиваем режим сохранения правил
        saveMode = chooseRuleSaveMode();
        if isempty(saveMode) || strcmp(saveMode, 'cancel')
            set(statusBar, 'String', 'Сохранение отменено');
            return;
        end
    
        % 2. Диалог сохранения файла
        [filename, pathname] = uiputfile('*.map', 'Сохранить как .map');
        if isequal(filename, 0)
            set(statusBar, 'String', 'Сохранение отменено');
            return;
        end
        fullpath = fullfile(pathname, filename);
    
        % --- Если файл не существует, создаём новый с базовой структурой ---
        if ~exist(fullpath, 'file')
            set(statusBar, 'String', 'Файл не существует. Создаём новый .map...');
            % Создаём шаблон карты
            template = getMapTemplate(mapSize);
            fid = fopen(fullpath, 'W', 'n', 'UTF-8');
            if fid == -1
                set(statusBar, 'String', 'Ошибка создания файла');
                return;
            end
            fprintf(fid, '%s', template);
            fclose(fid);
            set(statusBar, 'String', 'Создан шаблон .map. Теперь сохраняем данные...');
            % Теперь читаем этот файл, чтобы вставить наши данные
        end
    
        txt = fileread(fullpath);
    
        % Генерируем блоки
        xmlMixed = generateMixedGroupsXML();
        xmlRulesBlock = ['  <PLACEMENT_RULES run_rules="1">' newline ...
                         '    <OFF_LIMITS/>' newline ...
                         generatePlacementRulesXML() ...
                         '  </PLACEMENT_RULES>'];
        xmlStartsBlock = generateStartsXML();
    
        % --- 1. Проверяем наличие FCOORDS ---
        fcoordsEnd = strfind(txt, '</FCOORDS_SEEN_BY_LEADER>');
        if isempty(fcoordsEnd)
            % Если нет FCOORDS, добавляем их вручную
            set(statusBar, 'String', 'FCOORDS не найдены, добавляем заглушку...');
            % Ищем закрывающий </CASTMEMBERS> или другой тег
            castmembersEnd = strfind(txt, '</CASTMEMBERS>');
            if isempty(castmembersEnd)
                set(statusBar, 'String', 'Ошибка: не найден блок CASTMEMBERS');
                return;
            end
            % Вставляем FCOORDS перед </CASTMEMBERS>
            insertPos = castmembersEnd(1);
            txt = [txt(1:insertPos-1), '  <FCOORDS_SEEN_BY_LEADER/>' newline, txt(insertPos:end)];
            fcoordsEnd = strfind(txt, '</FCOORDS_SEEN_BY_LEADER>');
            if isempty(fcoordsEnd)
                set(statusBar, 'String', 'Ошибка: не удалось вставить FCOORDS');
                return;
            end
        end
    
        afterFcoords = txt(fcoordsEnd(1)+length('</FCOORDS_SEEN_BY_LEADER>'):end);
        rulesStartRel = strfind(afterFcoords, '<PLACEMENT_RULES');
        if isempty(rulesStartRel)
            set(statusBar, 'String', 'Ошибка: не найден Placement Rules');
            return;
        end
        rulesStartAbs = fcoordsEnd(1) + length('</FCOORDS_SEEN_BY_LEADER>') + rulesStartRel(1) - 1;
    
        rest = txt(rulesStartAbs:end);
        rulesEndRel = strfind(rest, '</PLACEMENT_RULES>');
        if isempty(rulesEndRel)
            set(statusBar, 'String', 'Ошибка: не найден закрывающий Placement Rules');
            return;
        end
        rulesEndAbs = rulesStartAbs + rulesEndRel(1) + length('</PLACEMENT_RULES>') - 1;
    
        if strcmp(saveMode, 'replace')
            txt = [txt(1:rulesStartAbs-1), xmlRulesBlock, txt(rulesEndAbs+1:end)];
        else
            oldRulesBlock = txt(rulesStartAbs:rulesEndAbs);
            newRulesInner = generatePlacementRulesXML();
            ruleStarts = strfind(newRulesInner, '<PLACEMENT_RULE ');
            filteredRules = '';
            for i = 1:length(ruleStarts)
                if i < length(ruleStarts)
                    ruleStr = newRulesInner(ruleStarts(i):ruleStarts(i+1)-1);
                else
                    ruleStr = newRulesInner(ruleStarts(i):end);
                end
                nameStart = strfind(ruleStr, 'name="');
                if ~isempty(nameStart)
                    nameStart = nameStart(1) + length('name="');
                    nameEnd = strfind(ruleStr(nameStart:end), '"');
                    if ~isempty(nameEnd)
                        name = ruleStr(nameStart:nameStart+nameEnd(1)-2);
                        if isempty(strfind(oldRulesBlock, ['name="' name '"']))
                            filteredRules = [filteredRules, ruleStr]; %#ok<AGROW>
                        end
                    end
                end
            end
            if ~isempty(filteredRules)
                insertPos = rulesEndAbs - length('</PLACEMENT_RULES>') + 1;
                txt = [txt(1:insertPos-1), filteredRules, txt(insertPos:end)];
                txt = regexprep(txt, '<PLACEMENT_RULES run_rules="0">', '<PLACEMENT_RULES run_rules="1">', 'once');
            end
        end
    
        % --- 2. Вставка Mixed Groups ---
        startTag = '<CASTMEMBER type="Group" name="Mixed Groups">';
        startIdx = strfind(txt, startTag);
        if isempty(startIdx)
            set(statusBar, 'String', 'Ошибка: не найден блок Mixed Groups');
            return;
        end
    
        depth = 1;
        pos = startIdx(1) + length(startTag);
        closeTagStart = 0;
        while depth > 0 && pos <= length(txt)
            nextOpen = strfind(txt(pos:end), '<CASTMEMBER');
            nextClose = strfind(txt(pos:end), '</CASTMEMBER>');
            if isempty(nextOpen) && isempty(nextClose), break; end
            if isempty(nextClose) || (~isempty(nextOpen) && nextOpen(1) < nextClose(1))
                depth = depth + 1;
                pos = pos + nextOpen(1) + length('<CASTMEMBER') - 1;
            else
                depth = depth - 1;
                if depth == 0
                    closeTagStart = pos + nextClose(1) - 1;
                    pos = pos + nextClose(1) + length('</CASTMEMBER>') - 1;
                    break;
                end
                pos = pos + nextClose(1) + length('</CASTMEMBER>') - 1;
            end
        end
        if depth ~= 0 || closeTagStart == 0
            set(statusBar, 'String', 'Ошибка: не найден закрывающий Mixed Groups');
            return;
        end
        closingTag = txt(closeTagStart:pos-1);
    
        before = txt(1:startIdx(1)-1);
        after  = txt(pos:end);
        txt = [before, startTag, newline, xmlMixed, newline, closingTag, after];
    
        % --- 3. Вставка стартовых точек ---
        if ~isempty(xmlStartsBlock)
            if contains(txt, '<STARTS/>')
                txt = strrep(txt, '<STARTS/>', ['<STARTS>' newline xmlStartsBlock '  </STARTS>']);
            else
                startsStart = strfind(txt, '<STARTS>');
                if ~isempty(startsStart)
                    rest = txt(startsStart(1):end);
                    startsEndRel = strfind(rest, '</STARTS>');
                    if ~isempty(startsEndRel)
                        absStEnd = startsStart(1) + startsEndRel(1) + length('</STARTS>') - 1;
                        txt = [txt(1:startsStart(1)+length('<STARTS>')-1), newline, xmlStartsBlock, txt(absStEnd-length('</STARTS>')+1:end)];
                    end
                end
            end
        end
    
        % Сохраняем
        fid = fopen(fullpath, 'W', 'n', 'UTF-8');
        if fid == -1
            set(statusBar, 'String', 'Ошибка создания файла');
            return;
        end
        fprintf(fid, '%s', txt);
        fclose(fid);
        set(statusBar, 'String', sprintf('Сохранено в %s (правила: %s)', filename, saveMode));
    end
    
    % --- Вспомогательная функция для создания шаблона .map ---
    function template = getMapTemplate(mapSize)
        % Создаёт минимальный .map файл с нужными тегами
        newline = char(10);
        template = ['<MAP map_xs="' num2str(mapSize) '" map_ys="' num2str(mapSize) '" ...>', newline, ...
                    '  <CASTMEMBERS>', newline, ...
                    '    <CASTMEMBER type="Group" name="Mixed Groups">', newline, ...
                    '    </CASTMEMBER>', newline, ...
                    '  </CASTMEMBERS>', newline, ...
                    '  <STARTS random="0"/>', newline, ...
                    '  <FCOORDS_SEEN_BY_LEADER/>', newline, ...
                    '  <PLACEMENT_RULES run_rules="1">', newline, ...
                    '    <OFF_LIMITS/>', newline, ...
                    '  </PLACEMENT_RULES>', newline, ...
                    '</MAP>'];
    end
    
    function xmlContent = generateXML_all()
    newline = char(10);
    xmlContent = '';
    
    % ===== MIXED GROUPS (здания) =====
    if ~isempty(points)
        for g = 1:length(mixedGroups)
            groupName = mixedGroups{g};
            buildingIndices = groupBuildings{g};
            
            if isempty(buildingIndices)
                continue;
            end
            
            xmlContent = [xmlContent, '      <CASTMEMBER type="MixedGroup" name="', groupName, '" cx="-1" cy="-1" starting_location_index="-1">', newline];
            
            for i = 1:length(buildingIndices)
                idx = buildingIndices(i);
                if idx > size(points, 1)
                    continue;
                end
                
                x = points(idx, 1);
                y = points(idx, 2);
                buildingInfo = buildingData{idx};
                
                coordX = x * SCALE_COORD;
                coordY = y * SCALE_COORD;
                
                left = coordX;
                right = coordX + 1;
                top = coordY;
                bottom = coordY + 1;
                
                who = '8';
                o = num2str(idx - 1);
                
                defendersXML = '';
                for d = 1:length(buildingInfo.defenders)
                    defStr = buildingInfo.defenders{d};
                    parts = strsplit(defStr);
                    if length(parts) >= 3
                        count = parts{1};
                        defType = strjoin(parts(3:end));
                        defendersXML = [defendersXML, '                <DEFENDER defenders_min="', count, '" defenders_max="', count, '" defender_type="', defType, '" defender_spawn_rate_override="-1"/>', newline];
                    end
                end
                
                buildingXML = ['        <LANDSCAPE_ENTRY difficulty_flags="15" type="build" name="', buildingInfo.buildingType, '(', o, ') Neutral(', who, ')">', newline, ...
                               '          <ROOT disallow_direct_access="1">', newline, ...
                               '            <HEADER encrypted="1" encrypted_ver="1" version="12" filter_flags="-129"/>', newline, ...
                               '            <BOUNDS left="', num2str(left), '" top="', num2str(top), '" right="', num2str(right), '" bottom="', num2str(bottom), '"/>', newline, ...
                               '            <BUILDS>', newline, ...
                               '              <BUILD type="', buildingInfo.buildingType, '" who="', who, '" o="', o, '" cx="0" cy="0" z="0." z_rot="0." no_weathering="0" damage="0" dont_attack="0" difficulty_flags="15" tribute="0" tribute_rate="0" tribute_as_defender="0" name="', buildingInfo.buildingName, '" grid_filters="0" processed_by_loader="1">', newline, ...
                               defendersXML, ...
                               '                <LEADERS>', newline, ...
                               '                  <LEADER friend_level="50." at_war="0" provoked="0" war_from_start="0"/>', newline, ...
                               '                  <LEADER friend_level="50." at_war="0" provoked="0" war_from_start="0"/>', newline, ...
                               '                  <LEADER friend_level="50." at_war="0" provoked="0" war_from_start="0"/>', newline, ...
                               '                  <LEADER friend_level="50." at_war="0" provoked="0" war_from_start="0"/>', newline, ...
                               '                  <LEADER friend_level="50." at_war="0" provoked="0" war_from_start="0"/>', newline, ...
                               '                  <LEADER friend_level="50." at_war="0" provoked="0" war_from_start="0"/>', newline, ...
                               '                  <LEADER friend_level="50." at_war="0" provoked="0" war_from_start="0"/>', newline, ...
                               '                  <LEADER friend_level="50." at_war="0" provoked="0" war_from_start="0"/>', newline, ...
                               '                </LEADERS>', newline, ...
                               '              </BUILD>', newline, ...
                               '            </BUILDS>', newline, ...
                               '          </ROOT>', newline, ...
                               '        </LANDSCAPE_ENTRY>', newline];
                
                xmlContent = [xmlContent, buildingXML];
            end
            
            xmlContent = [xmlContent, '        <CAST_LANDSCAPES/>', newline, ...
                                     '      </CASTMEMBER>', newline];
        end
    end

    % ===== ПУСТЫЕ ГРУППЫ СЛОЖНОСТИ (Diff_*) =====
    % Если они существуют в mixedGroups, экспортируем их как пустые CASTMEMBER
    diffGroupNames = {'Diff_Easy', 'Diff_Medium', 'Diff_Hard'};
    for d = 1:length(diffGroupNames)
        idx = find(strcmp(mixedGroups, diffGroupNames{d}), 1);
        if ~isempty(idx) && isempty(groupBuildings{idx})
            xmlContent = [xmlContent, '      <CASTMEMBER type="MixedGroup" name="', diffGroupNames{d}, '" cx="-1" cy="-1" starting_location_index="-1">', newline, ...
                                     '        <CAST_LANDSCAPES/>', newline, ...
                                     '      </CASTMEMBER>', newline];
        end
    end
    
    % ===== РЕСУРСЫ (TIMONIUM) =====
    if ~isempty(resourcePoints)
        for g = 1:length(resourceGroups)
            resIndices = resourceGroupData{g};
            if isempty(resIndices)
                continue;
            end
            
            groupName = resourceGroups{g};
            displayName = resourceGroupNames{g};
            xmlContent = [xmlContent, '      <CASTMEMBER type="MixedGroup" name="', groupName, '" cx="-1" cy="-1" starting_location_index="-1">', newline];
            
            for i = 1:length(resIndices)
                idx = resIndices(i);
                if idx > size(resourcePoints, 1)
                    continue;
                end
                
                x = resourcePoints(idx, 1);
                y = resourcePoints(idx, 2);
                sizeVal = resourcePoints(idx, 3);
                gatherers = resourcePoints(idx, 4);
                
                coordX = x * SCALE_COORD;
                coordY = y * SCALE_COORD;
                
                left = coordX;
                right = coordX + 1;
                top = coordY;
                bottom = coordY + 1;
                
                resourceData = getResourceData(sizeVal);
                
                resourceXML = ['        <LANDSCAPE_ENTRY difficulty_flags="15" type="timonium" name="', displayName, '">', newline, ...
                               '          <ROOT disallow_direct_access="1">', newline, ...
                               '            <HEADER encrypted="1" encrypted_ver="1" version="12" filter_flags="-1025"/>', newline, ...
                               '            <BOUNDS left="', num2str(left), '" top="', num2str(top), '" right="', num2str(right), '" bottom="', num2str(bottom), '"/>', newline, ...
                               '            <TIMONIUM_PATCHES>', newline, ...
                               '              <PATCH name="', displayName, '" num_gatherers="', num2str(gatherers), '" active="0" on_filename="timonium_', sprintf('%02d', sizeVal), '.xml">', newline, ...
                               '                <ROOT disallow_direct_access="1">', newline, ...
                               '                  <HEADER encrypted="1" encrypted_ver="1" version="12" filter_flags="1024"/>', newline, ...
                               '                  <BOUNDS left="', num2str(left), '" top="', num2str(top), '" right="', num2str(left + resourceData.patchWidth), '" bottom="', num2str(top + resourceData.patchHeight), '"/>', newline, ...
                               '                  <TERRAIN_VERTS binary_data="1">', newline, ...
                               '                    <CORNER_VERTS num="', num2str(resourceData.cornerNum), '" compressed="1" compressed_buff_size="', num2str(resourceData.cornerBuffSize), '" xmlns:dt="urn:schemas-microsoft-com:datatypes" dt:dt="bin.base64" size="', num2str(resourceData.cornerSize), '">', resourceData.cornerVerts, '</CORNER_VERTS>', newline, ...
                               '                    <CENTER_VERT_COLORS compressed="1" compressed_buff_size="', num2str(resourceData.centerBuffSize), '" xmlns:dt="urn:schemas-microsoft-com:datatypes" dt:dt="bin.base64" size="', num2str(resourceData.centerSize), '" num="', num2str(resourceData.centerNum), '">', resourceData.centerVerts, '</CENTER_VERT_COLORS>', newline, ...
                               '                  </TERRAIN_VERTS>', newline, ...
                               '                  <TERRAIN_BASETYPES saved_with_mapindices="1" binary_data="1" compressed="1" compressed_buff_size="', num2str(resourceData.baseBuffSize), '" xmlns:dt="urn:schemas-microsoft-com:datatypes" dt:dt="bin.base64" size="', num2str(resourceData.baseSize), '" num="', num2str(resourceData.baseNum), '">', resourceData.baseTypes, '</TERRAIN_BASETYPES>', newline, ...
                               '                  <TERRAIN_CODES binary_data="1">', newline, ...
                               '                    <TCOORD_CODES compressed="1" compressed_buff_size="', num2str(resourceData.tcoordBuffSize), '" xmlns:dt="urn:schemas-microsoft-com:datatypes" dt:dt="bin.base64" size="', num2str(resourceData.tcoordSize), '" num="', num2str(resourceData.tcoordNum), '">', resourceData.tcoordCodes, '</TCOORD_CODES>', newline, ...
                               '                    <WCOORD_CODES compressed="1" compressed_buff_size="', num2str(resourceData.wcoordBuffSize), '" xmlns:dt="urn:schemas-microsoft-com:datatypes" dt:dt="bin.base64" size="', num2str(resourceData.wcoordSize), '" num="', num2str(resourceData.wcoordNum), '">', resourceData.wcoordCodes, '</WCOORD_CODES>', newline, ...
                               '                  </TERRAIN_CODES>', newline, ...
                               '                  <TERRAIN_PREFABS binary_data="1">', newline, ...
                               '                    <FILENAMES/>', newline, ...
                               '                    <CASTNAMES/>', newline, ...
                               '                    <PREFAB_INFO num="0"/>', newline, ...
                               '                  </TERRAIN_PREFABS>', newline, ...
                               '                  <TREES version="1"/>', newline, ...
                               '                  <GRASS/>', newline, ...
                               '                  <UNITS/>', newline, ...
                               '                  <BUILDS/>', newline, ...
                               '                  <ITEMS/>', newline, ...
                               '                </ROOT>', newline, ...
                               '              </PATCH>', newline, ...
                               '            </TIMONIUM_PATCHES>', newline, ...
                               '          </ROOT>', newline, ...
                               '        </LANDSCAPE_ENTRY>', newline];
                
                xmlContent = [xmlContent, resourceXML];
            end
            
            xmlContent = [xmlContent, '        <CAST_LANDSCAPES/>', newline, ...
                                     '      </CASTMEMBER>', newline];
        end
    end
    
    % ===== СТАРТОВЫЕ ТОЧКИ =====
    if ~isempty(startPoints)
        xmlContent = [xmlContent, '    <STARTS random="0">', newline];
        
        for i = 1:size(startPoints, 1)
            x = startPoints(i, 1);
            y = startPoints(i, 2);
            g = startPoints(i, 3);
            xmlContent = [xmlContent, '      <START x="', num2str(x), '" y="', num2str(y), '" setup_name="default" group="', num2str(g), '"/>', newline];
        end
        
        xmlContent = [xmlContent, '    </STARTS>', newline];
    end
    
    % ===== PLACEMENT RULES =====
    % Всегда добавляем секцию правил, даже если нет пользовательских правил,
    % потому что обязательные правила реликвий должны присутствовать всегда.
    xmlContent = [xmlContent, '  <PLACEMENT_RULES run_rules="1">', newline];
    xmlContent = [xmlContent, '    <OFF_LIMITS/>', newline];
    
    % --- Обязательные правила реликвий ---
    % 6 реликвий с шансом 100%
    xmlContent = [xmlContent, '    <PLACEMENT_RULE name="Goody Boxes 100x6" type="1" number="6" chance="100" spacing="7" group_spacing="0" pattern="0" players_keep_away="7" players_stay_near="0" center_keep_away="0" center_stay_near="0" edge_keep_away="0" edge_stay_near="0" tribute_index="-1" tribute_string="Not Set" defenders_min="0" defenders_max="0" defender_spawn_rate_override="-1" defender_type="Default" village_type="Default" difficulty_flags="15">', newline];
    xmlContent = [xmlContent, '      <MIXED_GROUPS/>', newline];
    xmlContent = [xmlContent, '      <DEPENDANT_ENTRIES/>', newline];
    xmlContent = [xmlContent, '      <EXCLUSIVE_ENTRIES/>', newline];
    xmlContent = [xmlContent, '    </PLACEMENT_RULE>', newline];
    
    % 1 реликвия с шансом 70%
    xmlContent = [xmlContent, '    <PLACEMENT_RULE name="Goody Boxes 70x1" type="1" number="1" chance="70" spacing="7" group_spacing="0" pattern="0" players_keep_away="7" players_stay_near="0" center_keep_away="0" center_stay_near="0" edge_keep_away="0" edge_stay_near="0" tribute_index="-1" tribute_string="Not Set" defenders_min="0" defenders_max="0" defender_spawn_rate_override="-1" defender_type="Default" village_type="Default" difficulty_flags="15">', newline];
    xmlContent = [xmlContent, '      <MIXED_GROUPS/>', newline];
    xmlContent = [xmlContent, '      <DEPENDANT_ENTRIES/>', newline];
    xmlContent = [xmlContent, '      <EXCLUSIVE_ENTRIES/>', newline];
    xmlContent = [xmlContent, '    </PLACEMENT_RULE>', newline];
    
    % 1 реликвия с шансом 30%
    xmlContent = [xmlContent, '    <PLACEMENT_RULE name="Goody Boxes 30x1" type="1" number="1" chance="30" spacing="7" group_spacing="0" pattern="0" players_keep_away="7" players_stay_near="0" center_keep_away="0" center_stay_near="0" edge_keep_away="0" edge_stay_near="0" tribute_index="-1" tribute_string="Not Set" defenders_min="0" defenders_max="0" defender_spawn_rate_override="-1" defender_type="Default" village_type="Default" difficulty_flags="15">', newline];
    xmlContent = [xmlContent, '      <MIXED_GROUPS/>', newline];
    xmlContent = [xmlContent, '      <DEPENDANT_ENTRIES/>', newline];
    xmlContent = [xmlContent, '      <EXCLUSIVE_ENTRIES/>', newline];
    xmlContent = [xmlContent, '    </PLACEMENT_RULE>', newline];
    
    % --- Пользовательские правила (города, слоты, ресурсы) ---
    if ~isempty(placementRules)
        for r = 1:length(placementRules)
            rule = placementRules{r};
            xmlContent = [xmlContent, '    <PLACEMENT_RULE name="', rule.name, '" type="', rule.type, '" number="0" chance="', rule.chance, '" spacing="0" group_spacing="0" pattern="1" players_keep_away="0" players_stay_near="0" center_keep_away="0" center_stay_near="0" edge_keep_away="0" edge_stay_near="0" tribute_index="-1" tribute_string="Not Set" defenders_min="0" defenders_max="0" defender_spawn_rate_override="-1" defender_type="Default" village_type="Default" difficulty_flags="15">', newline];
            
            xmlContent = [xmlContent, '      <MIXED_GROUPS>', newline];
            if ~isempty(rule.mixedGroups)
                for mg = 1:size(rule.mixedGroups, 1)
                    xmlContent = [xmlContent, '        <MIXED_GROUP name="', rule.mixedGroups{mg,1}, '" multiplier="', rule.mixedGroups{mg,2}, '"/>', newline];
                end
            end
            xmlContent = [xmlContent, '      </MIXED_GROUPS>', newline];
            
            xmlContent = [xmlContent, '      <DEPENDANT_ENTRIES>', newline];
            if ~isempty(rule.dependant)
                for dep = 1:length(rule.dependant)
                    xmlContent = [xmlContent, '        <MIXED_GROUP name="', rule.dependant{dep}, '"/>', newline];
                end
            end
            xmlContent = [xmlContent, '      </DEPENDANT_ENTRIES>', newline];
            
            xmlContent = [xmlContent, '      <EXCLUSIVE_ENTRIES>', newline];
            if ~isempty(rule.exclusive)
                for exc = 1:length(rule.exclusive)
                    xmlContent = [xmlContent, '        <MIXED_GROUP name="', rule.exclusive{exc}, '"/>', newline];
                end
            end
            xmlContent = [xmlContent, '      </EXCLUSIVE_ENTRIES>', newline];
            
            xmlContent = [xmlContent, '    </PLACEMENT_RULE>', newline];
        end
    end
    
    xmlContent = [xmlContent, '  </PLACEMENT_RULES>', newline];

    if isempty(xmlContent)
        xmlContent = '<!-- Ничего не экспортировано -->';
    end
end

% ===== ФУНКЦИЯ С ШАБЛОНАМИ РЕСУРСОВ =====
    function resourceData = getResourceData(sizeVal)
    % Возвращает бинарные данные для заданного размера залежи
    % Данные скопированы 1 в 1 из игры с ПРАВИЛЬНЫМИ переносами строк
    
    switch sizeVal
        case 3
            resourceData = struct(...
                'patchWidth', 1344, 'patchHeight', 1344, ...
                'cornerNum', 64, 'cornerBuffSize', 323, 'cornerSize', 283, ...
                'cornerVerts', 'eJxjYAACRgYGBwYI/v+fgVagjsn3Ec0MRwG6LDIzKDcFAP9xBRQ=', ...
                'centerNum', 49, 'centerBuffSize', 257, 'centerSize', 223, ...
                'centerVerts', 'eJyzOfxb6QgDA4MhFP//D0TUA6K+ApeoaR4csCxm9SJCGQD/iMq3', ...
                'baseBuffSize', 63, 'baseSize', 47, 'baseNum', 12, ...
                'baseTypes', 'eJxjYGBg4IFhHgYDIMXw/38wYzsziMVgwOwoB2YwHGJOcWJgAABl1gU6', ...
                'tcoordBuffSize', 904, 'tcoordSize', 811, 'tcoordNum', 49, ...
                'tcoordCodes', ['eJxdzjsKQkEMheGYF8htXIKFG7C0E1yEtUuxcs0Wcn1A4PgPDDNfSObMbft87cLsaGbnz15X', newline, ...
                                'm7W35XduYIcDTrjghidD89QOB5xwwQ3Pm5qndjjsUdfLfy3RU3DD82/NVDsccMIFNzwzmqd2', newline, ...
                                'OOCEC254ejRP7XDACX/vh+V+0lqjZ2qaqXY44IQLbvgNTOsQUw=='], ...
                'wcoordBuffSize', 81, 'wcoordSize', 63, 'wcoordNum', 2, ...
                'wcoordCodes', ['eJybzuDAqcDAwMAExCxA/P8/AxiwMNnyAikHBm4In2E+U7YZAwMjVEyX5XwWSBQA1vgG', newline, ...
                                'mA==']);
            
        case 4
            resourceData = struct(...
        'patchWidth', 1344, 'patchHeight', 1728, ...
        'cornerNum', 80, 'cornerBuffSize', 393, 'cornerSize', 347, ...
        'cornerVerts', 'eJxjYGBgcGBkYAhggOD//xnoDuYxndKnv62owJylI4LKRgIAbMgFlA==', ...
        'centerNum', 63, 'centerBuffSize', 318, 'centerSize', 279, ...
        'centerVerts', 'eJxj+b1P4A8DA4M9FP//D0R0BAJ5Iv+oYU7MZt1WapgDBQCIJgOq', ...
        'baseBuffSize', 67, 'baseSize', 50, 'baseNum', 15, ...
        'baseTypes', 'eJxjYGBg4IdhfgYbIMXw/38GoyYLAxj8ZRJThLAYjFkafIEUAHctBUc=', ...
        'tcoordBuffSize', 1150, 'tcoordSize', 1035, 'tcoordNum', 63, ...
        'tcoordCodes', ['eJxdzssJAjEURuF4XyPMrF3biVZgD64EV+4s1TbsYNSBC78nEMIXLjm5LK/n28c4jTHO372u', newline, ...
                        'o9dxzNu5gw12OOCEC+6G9tQGOxxwwgX3m9pTG+xwwAkX3G9oT22w//swzfetqTMJF9z/1Kba', newline, ...
                        'YIcDTrjgntGe2mCHA0644L7TntpghwNOuMSP5Xbt5oSm2mCHA0644N/ao6c22OGAEy74A6KQ', newline, ...
                        'Ez0='], ...
        'wcoordBuffSize', 81, 'wcoordSize', 63, 'wcoordNum', 2, ...
        'wcoordCodes', ['eJybzuDAqcDAwMAExCxA/P8/AxiwMNnyAikHBm4In2E+U7YZAwMjVEyX5XwWSBQA1vgG', newline, ...
                        'mA==']);
            
        case 5
            resourceData = struct(...
                'patchWidth', 1536, 'patchHeight', 1728, ...
                'cornerNum', 90, 'cornerBuffSize', 437, 'cornerSize', 387, ...
                'cornerVerts', 'eJxjYGBgyGBkYIhigOD//xkGGmxiWpM40G5AA8UsU1/TzHAA32EG1A==', ...
                'centerNum', 72, 'centerBuffSize', 358, 'centerSize', 315, ...
                'centerVerts', 'eJx7L3f/mwIjA4MHAwT//w9EAwCkyspm09iKmGv3V1LTPAC7Yijc', ...
                'baseBuffSize', 68, 'baseSize', 51, 'baseNum', 20, ...
                'baseTypes', 'eJxjYGBgEEHCGgwnGP7/ZwADMeZoCQYYWMTM4QZhAQB6dgSq', ...
                'tcoordBuffSize', 1304, 'tcoordSize', 1175, 'tcoordNum', 72, ...
                'tcoordCodes', ['eJxdztkJQjEURdF4R1GwBmsQi/Dbil4JFmCbfjvBhcMOhLBCkp3r6f7aYq3bWmv7zvd7zTiv', newline, ...
                                '43/dwQY7HHDCBTc8Te2rDXY44IQLbnga2lcb7HDACRfc8LypfbXBDgeccMENzxvaVxvscMAJ', newline, ...
                                'F9zw3NH+z4/D86J/0DMOB5xwwQ3PGf2D2mCHA0644IZnT/tqgx0OOOGCG/6NPfpqgx0OOOGC', newline, ...
                                'G/4AwkEUcA=='], ...
                'wcoordBuffSize', 151, 'wcoordSize', 127, 'wcoordNum', 6, ...
                'wcoordCodes', ['eJw7zagSmsDAwMAGxBxA/P8/Aww4MHCDaUYoP4LpvgVMDCaOrCaRRW8nshgIMKGpQeZPYQu8', newline, ...
                                'BQDNtAn/']);
            
        case 6
            resourceData = struct(...
                'patchWidth', 1920, 'patchHeight', 1728, ...
                'cornerNum', 110, 'cornerBuffSize', 525, 'cornerSize', 467, ...
                'cornerVerts', 'eJxjYGBg2MHIwJDHAMH//zMMcnCLKej8QLuBRHCd5bIO/WwDAGAvB2s=', ...
                'centerNum', 90, 'centerBuffSize', 437, 'centerSize', 387, ...
                'centerVerts', 'eJxbnvbhSQYjA0MUAwT//w9Egx4ILKlWGmg3EAlOel+wxK8CAMJkcBI=', ...
                'baseBuffSize', 73, 'baseSize', 56, 'baseNum', 25, ...
                'baseTypes', 'eJxjYGBgkETC/40YdBj/M8BAP5OnPAMCdDCHB0FYAIjcBNY=', ...
                'tcoordBuffSize', 1621, 'tcoordSize', 1463, 'tcoordNum', 90, ...
                'tcoordCodes', ['eJxdzktKAzAUQNGY5OWD4MCpk+6pM1fjUrqZrkgc1yIEnicQwgn53I/36/utSvkspXw95+NR', newline, ...
                                'zriU17/1BVfccMeBB5544Y1PU+7LrrjhjgMPPPHCG5+G3JddccMdBx544oU3Pn/mvuyKG+44', newline, ...
                                '8MALL7zx+SP3ZVfccMeBB5544Y3Pm7kvu+KGOw488MQLb3zeyH3Zz76ft/vl317jTMeBB554', newline, ...
                                '4Y3PndyYXXHDHQceeOKFNz5ncl92xQ13HHjgiRfe+BfqNhj0'], ...
                'wcoordBuffSize', 147, 'wcoordSize', 123, 'wcoordNum', 6, ...
                'wcoordCodes', ['eJw7zegQmsDAwMAGxBxA/P8/Aww4MHCDaUYEfwZTugOYzYSmBqLOiEVsF6o+RiQ1TGh8AJaM', newline, ...
                                'B+A=']);
            
        case 7
            resourceData = struct(...
                'patchWidth', 1920, 'patchHeight', 1920, ...
                'cornerNum', 121, 'cornerBuffSize', 574, 'cornerSize', 511, ...
                'cornerVerts', ['eJzLTDFiesLIwFDJAMH//zOAQMDK8ANvnqzaxxy/wC7kk4gDAx4wXcD8gHD33H0nDfTsNqge', newline, ...
                                'tsenVsn3xP7dfVH7zigv3zez9P1+fGqfv2LY//Af4763/6T3Hyl3PICpolrVYTaE1eHEsj/j', newline, ...
                                '07W995iv7b3ypXb/vSU7sahHBduf7drruWrCfqePrwiqLZJbtDf+bs5+U7PLBNXenKe2T1F6', newline, ...
                                '/75dG+QQao95HHBAU7dFXv9A0zmOAxohyvtDGbxs0h5Pxxt2IMAh/HdvfoqHnbTIX4Jqmy8t', newline, ...
                                '2XNjZbxtft0Xu/ycjfbV/bfsJP8qH9ijuvbACZfTB+S45x0AACcJbMk='], ...
                'centerNum', 100, 'centerBuffSize', 481, 'centerSize', 427, ...
                'centerVerts', 'eJyr72NQnMDIwJDCAMH//wPRQIDAcj29gbEZBXz65Ro/0G7AAQALy5a5', ...
                'baseBuffSize', 73, 'baseSize', 56, 'baseNum', 25, ...
                'baseTypes', 'eJxjYGBgkETC/40YdBj/M8BAP5OnPAMCdDCHB0FYAIjcBNY=', ...
                'tcoordBuffSize', 1797, 'tcoordSize', 1623, 'tcoordNum', 100, ...
                'tcoordCodes', ['eJxdzttJBDAQAE3zXhS/LEAZSrGMq7gGq3BrCx7x0B9IuM8XhHBCHvN4q+/3Z5zzec65/c37', newline, ...
                                '/cx4O8+P9QkWWGGDHQ444YIbno62T7vgCjv+HBuccMEND+c5LYd22BttsMMBB9zxwB03PA2d', newline, ...
                                'b9thhx1O2LDjhDvueOCOM8/VDjvscMIGN5xxwQ1n3PGMPe1wwwEb3PHEBW/+4yn/xeN1wwkb', newline, ...
                                '3PHADTdc8cADD2O33LE3+g8bbHDADTfcccEd97g/1w1P2PDDAA1uuOGOGz5i+qX9aYcddtjg', newline, ...
                                'hz9eA9n7HnU='], ...
                'wcoordBuffSize', 147, 'wcoordSize', 123, 'wcoordNum', 6, ...
                'wcoordCodes', ['eJyz5555P4GBgYENiDmA+P9/BhhwYOBm6P9vsJ8Rwr3KctYbLAYDjFA1V1537WNE4gPBRq7/', newline, ...
                                '28BqmKBiB1ilwObA+AuO6O8HANJOE88=']);
            
        case 8
            resourceData = struct(...
                'patchWidth', 2112, 'patchHeight', 2112, ...
                'cornerNum', 144, 'cornerBuffSize', 675, 'cornerSize', 603, ...
                'cornerVerts', 'eJxjYGBgcGBiYJjAAMH//zMMRyDH/HnBQLuBLuASy5V/A+0GKAAAq1AHvQ==', ...
                'centerNum', 121, 'centerBuffSize', 578, 'centerSize', 515, ...
                'centerVerts', 'eJzTfmR36gkjA0MlAwT//w9EQxRY7KpNH2g3kACK0g6YD5ztxx8e3AthAQCkoO7h', ...
                'baseBuffSize', 85, 'baseSize', 67, 'baseNum', 36, ...
                'baseTypes', 'eJxjYGBgUEHC//8DCQY3Jn4eBhSwksnLmgEN3GQ+3gqkALmmBiY=', ...
                'tcoordBuffSize', 2166, 'tcoordSize', 1959, 'tcoordNum', 121, ...
                'tcoordCodes', ['eJxdzstJRTEUQNFrfieJ6NyZxdiUM0uwBruwLgt4yoPAcQVCWCGf/fTy8/YZ1/V+XdfH37zd', newline, ...
                                'rjNer8f7+oALrrjhjgcOPPHCG5/G3JtdcMUNdzxw4IkX3vg05d7sgituuOOBA0+88ManIfdm', newline, ...
                                'F1xxwx0PHHjihTc+f+be7IIrbrjjgQNPvPDG54/cm11wxQ33+/x+/or/zflM4IkX3vi8mZuz', newline, ...
                                'C6644Y4HDjzxwhufN3JvdsEVN9zxwIEnXnjjcyf3ZhdcccMdDxx44oU3Pmdyb3bBFTfc8cCB', newline, ...
                                'J15447OXe7MLrrjhjgcOPPHCG/8CZ1gfaQ=='], ...
                'wcoordBuffSize', 204, 'wcoordSize', 175, 'wcoordNum', 9, ...
                'wcoordCodes', ['eJzbysR3cAIDAwMnEAsA8f//DDDgwMANphnR+ExofIbfTCb1UHXIehjR9ID47qyCQXB9UHFk', newline, ...
                                'PUxoepjusTn0IokBAH3qCvM=']);
            
        case 9
            resourceData = struct(...
                'patchWidth', 2304, 'patchHeight', 2112, ...
                'cornerNum', 156, 'cornerBuffSize', 728, 'cornerSize', 651, ...
                'cornerVerts', 'eJxjYGBgKGBiYJjDAMH//zOMEGDGPPXTQLthwMA3FusrA+0GdAAABKgHcg==', ...
                'centerNum', 132, 'centerBuffSize', 622, 'centerSize', 555, ...
                'centerVerts', 'eJzj4/NsE2BiYGhhgOD//4FoqALf3fnGA+0GOgH5xbf/0tlKANsxFlY=', ...
                'baseBuffSize', 85, 'baseSize', 67, 'baseNum', 36, ...
                'baseTypes', 'eJxjYGBgUEHC//8DCQY3Jn4eBhSwksnLmgEN3GQ+3gqkALmmBiY=', ...
                'tcoordBuffSize', 2364, 'tcoordSize', 2139, 'tcoordNum', 132, ...
                'tcoordCodes', ['eJxdz7lNKDAQQEHj+whoAYlGKIeYmJAO6YYE/pewtIyzsez181d6fXqZKX2kf+shpe/vdNdT', newline, ...
                                'Oul3948zLrjihjseeOKFNz74Nsf+6IwLrrjhjgeeeOGND76NsT8644IrbrjjgSdeeOODb1Ps', newline, ...
                                'j8644Iob7njgiRfe+ODbEPujMy644oY7HnjihTc++L4Z+6MzLvj/rOfHzxb3Gmc6HnjihTc+', newline, ...
                                '+L4R/xCdccEVN9zxwBMvvPHBd2bsj8644Iob7njgiRfe+OA7I/ZHZ1xwxQ13PPDEC2988L0T', newline, ...
                                '+6MzLrjihjseeOKFNz74non90RkXXHHDHQ88o9/S+/1/PLPxwT+3LiHh'], ...
                'wcoordBuffSize', 204, 'wcoordSize', 175, 'wcoordNum', 9, ...
                'wcoordCodes', ['eJzbysR3cAIDAwMnEAsA8f//DDDgwMANphnR+ExofIbfTCb1UHXIehjR9ID47qyCQXB9UHFk', newline, ...
                                'PUxoepjusTn0IokBAH3qCvM=']);
            
        case 10
            resourceData = struct(...
                'patchWidth', 2304, 'patchHeight', 2496, ...
                'cornerNum', 182, 'cornerBuffSize', 842, 'cornerSize', 755, ...
                'cornerVerts', 'eJxjYGBguMHEwLCNAYL//2cYBSggi/nA6oF2w+AHTqxdGwbaDUQCALnEB54=', ...
                'centerNum', 156, 'centerBuffSize', 728, 'centerSize', 651, ...
                'centerVerts', 'eJxbl7vpVQETA8McBgj+/x+IRgEWoC+hUD3Qbhhy4L2HZCyxagHbw3ad', ...
                'baseBuffSize', 92, 'baseSize', 73, 'baseNum', 42, ...
                'baseTypes', 'eJxjYGBg0ELC//8zgEEQk7kgAzp4x1TniyHIsJIlZQMDAwDkSAaV', ...
                'tcoordBuffSize', 2787, 'tcoordSize', 2523, 'tcoordNum', 156, ...
                'tcoordCodes', ['eJxdz7ltHTAQQEGa9+HEHagyFfahLlSAFLkPl+HoW4EIrGezIXg8Pvr7x+dK6S19zY+Uns90', newline, ...
                                '5yWd9L36nzMuuOKGOx544oU3Pvg2x/7ojAuuuOGOB5544Y0Pvo2xPzrjgituuOOBJ15444Nv', newline, ...
                                'U+yPzrjgihvueOCJF9744NsQ+6MzLrjihjseeOKFNz74vhn7ozMuuOKGOx544oU3Pvi+Efuj', newline, ...
                                '87dff/3+E/8Q91TccMcDT7zwxgffO+MfojMuuOKGOx544oU3PvjeEfujMy644oY7HnjihTc+', newline, ...
                                '+J6J/dEZF1xxwx0PPPHCGx9898T+6IwLrrjhjgeeeOGND75rsT8644IrbrjjgSdeeOODv+Zv', newline, ...
                                'ebykn/whOuOCK26444EnXnjjg/8BjuEqeQ=='], ...
                'wcoordBuffSize', 204, 'wcoordSize', 175, 'wcoordNum', 9, ...
                'wcoordCodes', ['eJzbysR3cAIDAwMnEAsA8f//DDDgwMANphnR+ExofIbfTCb1UHXIehjR9ID47qyCQXB9UHFk', newline, ...
                                'PUxoepjusTn0IokBAH3qCvM=']);
            
        case 11
            resourceData = struct(...
                'patchWidth', 2304, 'patchHeight', 2688, ...
                'cornerNum', 195, 'cornerBuffSize', 899, 'cornerSize', 807, ...
                'cornerVerts', 'eJxjYGBg4GFmYDjMAMH//zOMAoKghbmUb6DdMERBH0vk8oF2A+kAADZ4BjA=', ...
                'centerNum', 168, 'centerBuffSize', 785, 'centerSize', 703, ...
                'centerVerts', 'eJyrm+sgsICJgWEFAwT//w9EQw3M3fxwxUC7gZZg5cTDnwbaDYMBLJ5+2xFVBADHDqr4', ...
                'baseBuffSize', 92, 'baseSize', 73, 'baseNum', 42, ...
                'baseTypes', 'eJxjYGBg0ELC//8zgEEQk7kgAzp4x1TniyHIsJIlZQMDAwDkSAaV', ...
                'tcoordBuffSize', 2998, 'tcoordSize', 2715, 'tcoordNum', 168, ...
                'tcoordCodes', ['eJxdz7ttHTEQQNEV/x85cgPK5ZKcuQ0HKkaB6lAPKkWx7Ac8AqMzwQKH4JKXf+fH+8u6rrfr', newline, ...
                                '/zxc19fXdebp2td99ZsTzrjgihvueOCJF974NMf+6IQzLrjihjseeOKFNz6NsT864YwLrrjh', newline, ...
                                'jgeeeOGNT1Psj04444IrbrjjgSdeeOPTEPujE8644Iob7njgiRfe+NwZ+6MTzrjgihvueOCJ', newline, ...
                                'F9743BH7oxPOuOCKG+544IkXvn1///zzHNfOufEN0QlnXHDFDXc88MQLb3zOiP3RCWdccMUN', newline, ...
                                'dzzwxAtvfP6J/dEJZ1xwxQ13PPDEC2989sT+6IQzLrjihjseeOKFNz5rsT864YwLrrjhjgee', newline, ...
                                'eOGNb/NIf3TCGRdcccMdDzzxwhvf5gf90QlnXHDFDXc88Iz+NV8/72+Iezb+B5r8LDE='], ...
                'wcoordBuffSize', 204, 'wcoordSize', 175, 'wcoordNum', 9, ...
                'wcoordCodes', ['eJzbysR3cAIDAwMnEAsA8f//DDDgwMANphnR+ExofIbfTCb1UHXIehjR9ID47qyCQXB9UHFk', newline, ...
                                'PUxoepjusTn0IokBAH3qCvM=']);
            
        case 12
            resourceData = struct(...
                'patchWidth', 2304, 'patchHeight', 2688, ...
                'cornerNum', 195, 'cornerBuffSize', 899, 'cornerSize', 807, ...
                'cornerVerts', 'eJxjYGBg4GFmYDjMAMH//zOMAoKghbmUb6DdMERBH0vk8oF2A+kAADZ4BjA=', ...
                'centerNum', 168, 'centerBuffSize', 785, 'centerSize', 703, ...
                'centerVerts', 'eJyrm+sgsICJgWEFAwT//w9EQw3M3fxwxUC7gZZg5cTDnwbaDYMBLJ5+2xFVBADHDqr4', ...
                'baseBuffSize', 92, 'baseSize', 73, 'baseNum', 42, ...
                'baseTypes', 'eJxjYGBg0ELC//8zgEEQk7kgAzp4x1TniyHIsJIlZQMDAwDkSAaV', ...
                'tcoordBuffSize', 2998, 'tcoordSize', 2715, 'tcoordNum', 168, ...
                'tcoordCodes', ['eJxdz7ttHTEQQNEV/x85cgPK5ZKcuQ0HKkaB6lAPKkWx7Ac8AqMzwQKH4JKXf+fH+8u6rrfr', newline, ...
                                '/zxc19fXdebp2td99ZsTzrjgihvueOCJF974NMf+6IQzLrjihjseeOKFNz6NsT864YwLrrjh', newline, ...
                                'jgeeeOGNT1Psj04444IrbrjjgSdeeOPTEPujE8644Iob7njgiRfe+NwZ+6MTzrjgihvueOCJ', newline, ...
                                'F9743BH7oxPOuOCKG+544IkXvn1///zzHNfOufEN0QlnXHDFDXc88MQLb3zOiP3RCWdccMUN', newline, ...
                                'dzzwxAtvfP6J/dEJZ1xwxQ13PPDEC2989sT+6IQzLrjihjseeOKFNz5rsT864YwLrrjhjgee', newline, ...
                                'eOGNb/NIf3TCGRdcccMdDzzxwhvf5gf90QlnXHDFDXc88Iz+NV8/72+Iezb+B5r8LDE='], ...
                'wcoordBuffSize', 257, 'wcoordSize', 223, 'wcoordNum', 12, ...
                'wcoordCodes', ['eJxbxCwfeYCBgYEHiAWA+P9/BhhwYOAG04xofCY0PkwNmO/F/HoJlM+IpocRTQ8Tqh38bLkP', newline, ...
                                'UcSY0NSAADOau5jR1EP5Hzh83MBiAEi2DGM=']);
    end
end
    
    function wcoordCodes = generateWCoordCodes(size)
        % Генерация WCOORD_CODES для заданного размера
        % Это упрощенная версия, в реальности данные должны быть корректными
        base64data = 'eJybzuDAqcDAwMAExCxA/P8/AxiwMNnyAikHBm4In2E+U7YZAwMjVEyX5XwWSBQA1vgGmA==';
        wcoordCodes = base64data;
    end

    function toggleSymX()
        symXEnabled = get(symXCheck, 'Value');
        if symXEnabled
            set(symLineX, 'Visible', 'on');
        else
            set(symLineX, 'Visible', 'off');
        end
        updateSymmetryStatus();
    end
    
    function toggleSymY()
        symYEnabled = get(symYCheck, 'Value');
        if symYEnabled
            set(symLineY, 'Visible', 'on');
        else
            set(symLineY, 'Visible', 'off');
        end
        updateSymmetryStatus();
    end
    
    function toggleSymDiag1()
        symDiag1Enabled = get(symDiag1Check, 'Value');
        if symDiag1Enabled
            set(symLineDiag1, 'Visible', 'on');
        else
            set(symLineDiag1, 'Visible', 'off');
        end
        updateSymmetryStatus();
    end
    
    function toggleSymDiag2()
        symDiag2Enabled = get(symDiag2Check, 'Value');
        if symDiag2Enabled
            set(symLineDiag2, 'Visible', 'on');
        else
            set(symLineDiag2, 'Visible', 'off');
        end
        updateSymmetryStatus();
    end
    
    function updateSymmetryStatus()
        statusParts = {};
        if symXEnabled
            statusParts{end+1} = 'X';
        end
        if symYEnabled
            statusParts{end+1} = 'Y';
        end
        if symDiag1Enabled
            statusParts{end+1} = 'Diag1';
        end
        if symDiag2Enabled
            statusParts{end+1} = 'Diag2';
        end
        if rotationSymmetryEnabled
            statusParts{end+1} = sprintf('Rot(%d)', playerCount);
        end
        
        if isempty(statusParts)
            set(symStatusText, 'String', 'Симметрия выключена');
        else
            set(symStatusText, 'String', sprintf('Симметрия: %s', strjoin(statusParts, ', ')));
        end
    end

    % Инициализация отображения вариантов охраны на вкладке "Вариативность"
    for lev = 1:3
        refreshVariantList(lev);
    end
    updateUnusedPopups(); 

    set(ax, 'ButtonDownFcn', []);
    set(ax, 'UIContextMenu', []);
    set(ax, 'XLim', [0, mapSize], 'YLim', [0, mapSize]);
    set(ax, 'XLimMode', 'manual', 'YLimMode', 'manual');

    % ========== ФУНКЦИИ ВАРИАТИВНОСТИ (сложность) ==========
    
    function selectVariant(lev, src)
        % Просто обновляем выбранный индекс
        % Ничего дополнительного не требуется
    end

    function addVariant(lev)
        % Создаём новый пустой вариант и открываем редактор
        newIdx = length(difficultyDefenders{lev}) + 1;
        difficultyDefenders{lev}{newIdx} = {};  % пустой список защитников
        openDefenderEditor(lev, newIdx);
        refreshVariantList(lev);
        updateUnusedPopups();
    end

    function editVariant(lev)
        idx = get(variantList(lev), 'Value');
        if idx > length(difficultyDefenders{lev})
            return;
        end
        openDefenderEditor(lev, idx);
        refreshVariantList(lev);
        updateUnusedPopups();
    end

    function deleteVariant(lev)
        idx = get(variantList(lev), 'Value');
        if idx > length(difficultyDefenders{lev})
            return;
        end
        difficultyDefenders{lev}(idx) = [];
        if idx > length(difficultyDefenders{lev})
            set(variantList(lev), 'Value', max(1, length(difficultyDefenders{lev})));
        end
        refreshVariantList(lev);
        updateUnusedPopups();
    end

    function refreshVariantList(lev)
        % Обновляет содержимое listbox для уровня lev
        defs = difficultyDefenders{lev};
        if isempty(defs)
            set(variantList(lev), 'String', {'(нет вариантов)'}, 'Value', 1);
        else
            items = cell(1, length(defs));
            for i = 1:length(defs)
                if isempty(defs{i})
                    items{i} = sprintf('Вариант %d: (пусто)', i);
                else
                    items{i} = sprintf('Вариант %d: %s', i, strjoin(defs{i}, ', '));
                end
            end
            set(variantList(lev), 'String', items);
            if get(variantList(lev), 'Value') > length(items)
                set(variantList(lev), 'Value', length(items));
            end
        end
    end

    function openDefenderEditor(lev, variantIdx)
        % Открывает модальное окно для редактирования списка защитников
        % lev – уровень сложности (1-3), variantIdx – индекс варианта
        dlg = dialog('Name', sprintf('Охрана: %s - Вариант %d', difficultyLevels{lev}, variantIdx), ...
                     'Position', [400, 300, 380, 440], ...  % немного увеличили высоту
                     'WindowStyle', 'modal');
        
        % Список защитников (показываем текущий набор)
        currentDefs = difficultyDefenders{lev}{variantIdx};
        if isempty(currentDefs)
            currentDefs = {};
        end
        
        % Listbox
        lb = uicontrol('Parent', dlg, 'Style', 'listbox', ...
                       'String', currentDefs, ...
                       'Units', 'pixels', 'Position', [20, 120, 200, 250], ...
                       'Value', 1, 'Max', 2);
        
        % Элементы для добавления нового защитника
        uicontrol('Parent', dlg, 'Style', 'text', 'String', 'Тип:', ...
                  'Position', [230, 390, 30, 20], 'HorizontalAlignment', 'left');
        typePopup = uicontrol('Parent', dlg, 'Style', 'popupmenu', ...
                             'String', defenderTypes(:,1), ...
                             'Position', [260, 390, 100, 22]);
        
        % Кастомный защитник
        uicontrol('Parent', dlg, 'Style', 'text', 'String', 'custom:', ...
                  'Position', [230, 365, 50, 18], 'HorizontalAlignment', 'left');
        customEdit = uicontrol('Parent', dlg, 'Style', 'edit', ...
                               'String', '', ...
                               'Position', [280, 365, 80, 22]);
        
        uicontrol('Parent', dlg, 'Style', 'text', 'String', 'Кол-во:', ...
                  'Position', [230, 335, 50, 20], 'HorizontalAlignment', 'left');
        countEdit = uicontrol('Parent', dlg, 'Style', 'edit', ...
                             'String', '2', 'Position', [275, 335, 50, 22]);
        
        uicontrol('Parent', dlg, 'Style', 'pushbutton', 'String', '+ Добавить', ...
                  'Position', [230, 295, 100, 30], ...
                  'Callback', @(~,~) addDefToVariant());
        uicontrol('Parent', dlg, 'Style', 'pushbutton', 'String', 'Удалить', ...
                  'Position', [230, 255, 100, 30], ...
                  'Callback', @(~,~) removeDefFromVariant());
        
        % Кнопки Сохранить/Отмена
        uicontrol('Parent', dlg, 'Style', 'pushbutton', 'String', 'Сохранить', ...
                  'Position', [80, 30, 100, 40], ...
                  'Callback', @(~,~) saveAndClose());
        uicontrol('Parent', dlg, 'Style', 'pushbutton', 'String', 'Отмена', ...
                  'Position', [200, 30, 100, 40], ...
                  'Callback', @(~,~) delete(dlg));
        
        % Вложенные функции модального окна
        function addDefToVariant()
            customName = strtrim(get(customEdit, 'String'));
            if ~isempty(customName)
                defType = customName;   % используем кастомное имя
            else
                idx = get(typePopup, 'Value');
                defType = defenderTypes{idx, 1};
            end
            cnt = str2double(get(countEdit, 'String'));
            if isnan(cnt) || cnt < 1
                cnt = 1;
            end
            newEntry = sprintf('%d x %s', cnt, defType);
            currentList = get(lb, 'String');
            if isempty(currentList) || isequal(currentList, {''})
                currentList = {newEntry};
            else
                currentList{end+1} = newEntry;
            end
            set(lb, 'String', currentList);
            set(customEdit, 'String', '');  % очищаем поле после добавления
        end
        
        function removeDefFromVariant()
            sel = get(lb, 'Value');
            currentList = get(lb, 'String');
            if isempty(currentList) || isequal(currentList, {''})
                return;
            end
            currentList(sel) = [];
            set(lb, 'String', currentList, 'Value', min(sel(1), length(currentList)));
        end
        
        function saveAndClose()
            finalList = get(lb, 'String');
            if isempty(finalList) || (iscell(finalList) && isempty(finalList{1}))
                finalList = {};
            end
            difficultyDefenders{lev}{variantIdx} = finalList;
            refreshVariantList(lev);
            updateUnusedPopups();
            delete(dlg);
        end
    end

  % ========== ФУНКЦИИ УПРАВЛЕНИЯ ГОРОДАМИ ==========
    
    function toggleCityPlaceMode()
        cityPlaceMode = ~cityPlaceMode;
        if cityPlaceMode
            set(cityPlaceBtn, 'BackgroundColor', [0.5, 0.8, 1]);
            set(cityPlaceStatus, 'String', 'Статус: ВКЛ', 'ForegroundColor', [0, 0.8, 0]);
            if placeMode, placeMode = false; set(placeModeStatus, 'String', 'Статус: ВЫКЛ', 'ForegroundColor', [1, 0, 0]); end
            if resourceMode, resourceMode = false; set(resourceModeStatus, 'String', 'Статус: ВЫКЛ', 'ForegroundColor', [1, 0, 0]); end
            if startPointMode, startPointMode = false; end
            set(ax, 'ButtonDownFcn', @addCityPoint);
            set(statusBar, 'String', 'Режим размещения городов включен. Кликните на карту.');
        else
            set(cityPlaceBtn, 'BackgroundColor', [0.7, 0.9, 1]);
            set(cityPlaceStatus, 'String', 'Статус: ВЫКЛ', 'ForegroundColor', [1, 0, 0]);
            set(ax, 'ButtonDownFcn', []);
            set(statusBar, 'String', 'Режим размещения городов выключен.');
        end
    end

    function addCityPoint(~, event)
        if ~cityPlaceMode, return; end
        clickX = event.IntersectionPoint(1);
        clickY = event.IntersectionPoint(2);
        if clickX < 0 || clickX > mapSize || clickY < 0 || clickY > mapSize, return; end
        x = round(clickX); y = round(clickY);
        x = max(0, min(mapSize, x)); y = max(0, min(mapSize, y));
        
        uniquePts = [];
        uniquePts = addUniqueCoordToList(uniquePts, x, y);
        
        if stepSymmetryEnabled
            curX = x; curY = y;
            if symXEnabled, curX = mapSize - curX; end
            if symYEnabled, curY = mapSize - curY; end
            if symDiag1Enabled, tmp = curX; curX = curY; curY = tmp; end
            if symDiag2Enabled, tmp = curX; curX = mapSize - curY; curY = mapSize - tmp; end
            if ~(curX == x && curY == y)
                uniquePts = addUniqueCoordToList(uniquePts, curX, curY);
            end
        else
            if symXEnabled, uniquePts = addUniqueCoordToList(uniquePts, mapSize - x, y); end
            if symYEnabled, uniquePts = addUniqueCoordToList(uniquePts, x, mapSize - y); end
            if symXEnabled && symYEnabled, uniquePts = addUniqueCoordToList(uniquePts, mapSize - x, mapSize - y); end
            if symDiag1Enabled, uniquePts = addUniqueCoordToList(uniquePts, y, x); end
            if symDiag2Enabled, uniquePts = addUniqueCoordToList(uniquePts, mapSize - y, mapSize - x); end
            if symDiag1Enabled && symDiag2Enabled, uniquePts = addUniqueCoordToList(uniquePts, mapSize - x, mapSize - y); end
            if symXEnabled && symYEnabled && symDiag1Enabled && symDiag2Enabled
                uniquePts = addUniqueCoordToList(uniquePts, mapSize - y, x);
                uniquePts = addUniqueCoordToList(uniquePts, y, mapSize - x);
            end
        end
        if rotationSymmetryEnabled && playerCount >= 2
            center = mapSize/2; dx = x - center; dy = y - center;
            angle = 2 * pi / playerCount;
            for k = 1:(playerCount - 1)
                rotAngle = k * angle;
                newDx = dx * cos(rotAngle) - dy * sin(rotAngle);
                newDy = dx * sin(rotAngle) + dy * cos(rotAngle);
                newX = round(center + newDx); newY = round(center + newDy);
                if newX >= 0 && newX <= mapSize && newY >= 0 && newY <= mapSize
                    uniquePts = addUniqueCoordToList(uniquePts, newX, newY);
                end
            end
        end
        
        % Если симметрия включена – все точки объединяем в один город.
        % Если нет – каждая точка становится отдельным городом.
        if any([symXEnabled, symYEnabled, symDiag1Enabled, symDiag2Enabled, rotationSymmetryEnabled])
            % Группируем все точки в один город
            cityCounter = cityCounter + 1;
            cityPoints{cityCounter} = uniquePts;
            cityHandles{cityCounter} = [];
            cityTextHandles{cityCounter} = [];
            for i = 1:size(uniquePts, 1)
                h = plot(ax, uniquePts(i,1), uniquePts(i,2), 's', ...
                         'MarkerSize', 14, 'MarkerFaceColor', [0.8, 0.8, 1], ...
                         'MarkerEdgeColor', 'k', 'LineWidth', 2, ...
                         'Tag', sprintf('city_%d', cityCounter));
                cityHandles{cityCounter} = [cityHandles{cityCounter}; h];
                t = text(ax, uniquePts(i,1)+3, uniquePts(i,2)+3, sprintf('C%d', cityCounter), ...
                         'FontSize', 8, 'FontWeight', 'bold', 'Color', [0, 0, 0.6]);
                cityTextHandles{cityCounter} = [cityTextHandles{cityCounter}; t];
            end
            % Инициализируем охрану (не назначена)
            cityDefenders{cityCounter, 1} = [];
            cityDefenders{cityCounter, 2} = [];
            cityDefenders{cityCounter, 3} = [];
        else
            % Без симметрии – каждая точка отдельный город
            for i = 1:size(uniquePts, 1)
                cityCounter = cityCounter + 1;
                cityPoints{cityCounter} = uniquePts(i,:);
                h = plot(ax, uniquePts(i,1), uniquePts(i,2), 's', ...
                         'MarkerSize', 14, 'MarkerFaceColor', [0.8, 0.8, 1], ...
                         'MarkerEdgeColor', 'k', 'LineWidth', 2, ...
                         'Tag', sprintf('city_%d', cityCounter));
                cityHandles{cityCounter} = h;
                t = text(ax, uniquePts(i,1)+3, uniquePts(i,2)+3, sprintf('C%d', cityCounter), ...
                         'FontSize', 8, 'FontWeight', 'bold', 'Color', [0, 0, 0.6]);
                cityTextHandles{cityCounter} = t;
                cityDefenders{cityCounter, 1} = [];
                cityDefenders{cityCounter, 2} = [];
                cityDefenders{cityCounter, 3} = [];
            end
        end
        
        updateCityList();
        renumberCityLabels();
        set(ax, 'XLim', [0, mapSize], 'YLim', [0, mapSize]);
        set(ax, 'XLimMode', 'manual', 'YLimMode', 'manual');
    end

    function u = addUniqueCoordToList(u, xx, yy)
        if xx < 0 || xx > mapSize || yy < 0 || yy > mapSize, return; end
        for i = 1:size(u, 1)
            if u(i,1) == xx && u(i,2) == yy, return; end
        end
        u = [u; xx, yy];
    end

    function updateCityList()
        if cityCounter == 0
            set(cityListBox, 'String', {'(нет городов)'});
            set(cityInfoText, 'String', 'Городов: 0');
        else
            items = cell(cityCounter, 1);
            for i = 1:cityCounter
                pts = cityPoints{i};
                numPts = size(pts, 1);
                if numPts == 1
                    coordStr = sprintf('(%d, %d)', pts(1,1), pts(1,2));
                else
                    coordStr = sprintf('(%d точек)', numPts);
                end
                % Проверяем статус охраны
                easyCnt = length(cityDefenders{i, 1});
                medCnt  = length(cityDefenders{i, 2});
                hardCnt = length(cityDefenders{i, 3});
                if easyCnt>0 && medCnt>0 && hardCnt>0
                    guardStatus = sprintf(' [E:%d вар.] [M:%d вар.] [H:%d вар.]', easyCnt, medCnt, hardCnt);
                elseif easyCnt>0 || medCnt>0 || hardCnt>0
                    guardStatus = sprintf(' [Охрана: частично (E:%d,M:%d,H:%d)]', easyCnt, medCnt, hardCnt);
                else
                    guardStatus = ' [Без охраны]';
                end
                    items{i} = sprintf('#%d: %s%s', i, coordStr, guardStatus);
                end
            set(cityListBox, 'String', items);
            set(cityInfoText, 'String', sprintf('Городов: %d', cityCounter));
            if selectedCity > cityCounter, selectedCity = max(1, cityCounter); end
        end

        if selectedCity > cityCounter
            selectedCity = max(1, cityCounter);
        end
        % Гарантируем допустимое Value
        curVal = get(cityListBox, 'Value');
        if isempty(curVal) || any(curVal > cityCounter)
            set(cityListBox, 'Value', max(1, cityCounter));
        end
    end

    function selectCityFromList()
        sel = get(cityListBox, 'Value');
        if isempty(sel), return; end
        idx = sel(1);
        if idx <= cityCounter
            selectedCity = idx;
            set(statusBar, 'String', sprintf('Выбран город #%d', idx));
        end
    end

    function assignCityDefenders()
        if selectedCity < 1 || selectedCity > cityCounter
            set(statusBar, 'String', 'Сначала выберите город из списка!');
            return;
        end
        dlg = dialog('Name', sprintf('Охрана города #%d', selectedCity), ...
                     'Position', [400, 300, 450, 420], 'WindowStyle', 'modal');
        uicontrol('Parent', dlg, 'Style', 'text', ...
                  'String', 'Выберите варианты охраны (Ctrl+Click для нескольких):', ...
                  'FontSize', 10, 'FontWeight', 'bold', ...
                  'Position', [15, 380, 420, 25]);
        
        listboxes = gobjects(1,3);
        textY = [365, 265, 165];
        listY = [280, 180, 80];
        for lev = 1:3
            uicontrol('Parent', dlg, 'Style', 'text', 'String', difficultyLevels{lev}, ...
                      'Position', [20, textY(lev), 50, 20]);
            variants = difficultyDefenders{lev};
            if isempty(variants)
                items = {'(нет вариантов)'};
            else
                items = cell(1, length(variants));
                for v = 1:length(variants)
                    if isempty(variants{v})
                        items{v} = sprintf('%d: (пусто)', v);
                    else
                        items{v} = sprintf('%d: %s', v, strjoin(variants{v}, ', '));
                    end
                end
            end
            listboxes(lev) = uicontrol('Parent', dlg, 'Style', 'listbox', ...
                                       'String', items, ...
                                       'Position', [80, listY(lev), 280, 80], ...
                                       'Max', 2, 'Min', 0);
            % Восстанавливаем выделение, если индексы ещё актуальны
            if ~isempty(cityDefenders{selectedCity, lev})
                validIdx = cityDefenders{selectedCity, lev};
                if ~isempty(variants) && all(validIdx >= 1) && all(validIdx <= length(variants))
                    set(listboxes(lev), 'Value', validIdx);
                else
                    % Индексы устарели (варианты удалили) – сбрасываем сохранённые
                    cityDefenders{selectedCity, lev} = [];
                    updateCityList();
                end
            end
            % Кнопка создания нового варианта
            uicontrol('Parent', dlg, 'Style', 'pushbutton', 'String', '+', ...
                      'Position', [370, listY(lev)+55, 30, 22], ...
                      'TooltipString', 'Создать новый вариант', ...
                      'Callback', @(~,~) createAndSelectVariant(lev, listboxes(lev)));
        end
        
        uicontrol('Parent', dlg, 'Style', 'pushbutton', 'String', 'Сохранить', ...
                  'Position', [140, 30, 100, 40], ...
                  'Callback', @(~,~) saveCityDef());
        uicontrol('Parent', dlg, 'Style', 'pushbutton', 'String', 'Отмена', ...
                  'Position', [260, 30, 100, 40], ...
                  'Callback', @(~,~) delete(dlg));
        
        function createAndSelectVariant(lev, lb)
            newIdx = length(difficultyDefenders{lev}) + 1;
            difficultyDefenders{lev}{newIdx} = {};
            openDefenderEditor(lev, newIdx);
            refreshVariantList(lev);
            updateUnusedPopups();
            variants = difficultyDefenders{lev};
            items = cell(1, length(variants));
            for v = 1:length(variants)
                if isempty(variants{v})
                    items{v} = sprintf('%d: (пусто)', v);
                else
                    items{v} = sprintf('%d: %s', v, strjoin(variants{v}, ', '));
                end
            end
            set(lb, 'String', items);
            set(lb, 'Value', newIdx);
        end
        
        function saveCityDef()
            for lev = 1:3
                sel = get(listboxes(lev), 'Value');
                if isempty(difficultyDefenders{lev})
                    cityDefenders{selectedCity, lev} = [];
                else
                    valid = sel(sel >= 1 & sel <= length(difficultyDefenders{lev}));
                    cityDefenders{selectedCity, lev} = valid(:)';
                end
            end
            delete(dlg);
            updateCityList();
            set(statusBar, 'String', sprintf('Охрана для города #%d назначена', selectedCity));
        end
    end

    function mergeSelectedCities()
        sel = get(cityListBox, 'Value');
        if length(sel) < 2
            set(statusBar, 'String', 'Выделите минимум два города для объединения');
            return;
        end
        % Убедимся, что индексы в допустимых пределах
        sel = sel(sel >= 1 & sel <= cityCounter);
        if length(sel) < 2
            set(statusBar, 'String', 'Ошибка выделения');
            return;
        end
        
        % Первый выделенный город станет "основным"
        targetIdx = sel(1);
        sourceIndices = sel(2:end);  % остальные будем присоединять к нему
        
        % Объединяем точки: собираем все точки из исходных городов
        allPts = cityPoints{targetIdx};
        for s = sourceIndices
            allPts = [allPts; cityPoints{s}];  % объединяем матрицы координат
        end
        % Удаляем возможные дубликаты точек (на всякий случай)
        allPts = unique(allPts, 'rows', 'stable');
        cityPoints{targetIdx} = allPts;
        
        % Охрана остаётся от основного города (targetIdx). При желании можно было бы спросить пользователя, но оставим так.
        % Обновляем графические элементы основного города: удаляем старые и рисуем новые
        % Удаляем старые handles основного города
        if ~isempty(cityHandles{targetIdx})
            for h = cityHandles{targetIdx}'
                if ishandle(h), delete(h); end
            end
        end
        if ~isempty(cityTextHandles{targetIdx})
            for t = cityTextHandles{targetIdx}'
                if ishandle(t), delete(t); end
            end
        end
        % Рисуем заново все точки
        cityHandles{targetIdx} = [];
        cityTextHandles{targetIdx} = [];
        for i = 1:size(allPts, 1)
            h = plot(ax, allPts(i,1), allPts(i,2), 's', ...
                     'MarkerSize', 14, 'MarkerFaceColor', [0.8, 0.8, 1], ...
                     'MarkerEdgeColor', 'k', 'LineWidth', 2, ...
                     'Tag', sprintf('city_%d', targetIdx));
            cityHandles{targetIdx} = [cityHandles{targetIdx}; h];
            t = text(ax, allPts(i,1)+3, allPts(i,2)+3, sprintf('C%d', targetIdx), ...
                     'FontSize', 8, 'FontWeight', 'bold', 'Color', [0, 0, 0.6]);
            cityTextHandles{targetIdx} = [cityTextHandles{targetIdx}; t];
        end
        
        % Удаляем исходные города (sourceIndices) – с конца, чтобы не сбить индексы
        sortedSources = sort(sourceIndices, 'descend');
        for i = 1:length(sortedSources)
            idx = sortedSources(i);
            % Удаляем графику
            if ~isempty(cityHandles{idx})
                for h = cityHandles{idx}'
                    if ishandle(h), delete(h); end
                end
            end
            if ~isempty(cityTextHandles{idx})
                for t = cityTextHandles{idx}'
                    if ishandle(t), delete(t); end
                end
            end
            % Удаляем из cell-массивов
            cityPoints(idx) = [];
            cityHandles(idx) = [];
            cityTextHandles(idx) = [];
            cityDefenders(idx, :) = [];
            cityCounter = cityCounter - 1;
        end
        
        % Корректируем selectedCity (можно сбросить или оставить на основном)
        selectedCity = targetIdx;
        % Обновляем список
        updateCityList();
        renumberCityLabels();
        set(statusBar, 'String', sprintf('Объединено %d городов. Новый размер: %d точек', length(sourceIndices)+1, size(allPts,1)));
        set(cityListBox, 'Value', targetIdx);
    end

    function deleteCity()
        if selectedCity < 1 || selectedCity > cityCounter
            set(statusBar, 'String', 'Сначала выберите город!');
            return;
        end
        % Удаляем графические объекты
        if ~isempty(cityHandles{selectedCity})
            for h = cityHandles{selectedCity}'
                if ishandle(h), delete(h); end
            end
        end
        if ~isempty(cityTextHandles{selectedCity})
            for t = cityTextHandles{selectedCity}'
                if ishandle(t), delete(t); end
            end
        end
        % Удаляем из cell массивов
        cityPoints(selectedCity) = [];
        cityHandles(selectedCity) = [];
        cityTextHandles(selectedCity) = [];
        cityDefenders(selectedCity, :) = [];
        cityCounter = cityCounter - 1;
        if selectedCity > cityCounter, selectedCity = max(1, cityCounter); end
        updateCityList();
        renumberCityLabels();
        % Сбросим выделение на первый существующий город (если есть)
        if cityCounter > 0
            set(cityListBox, 'Value', 1);
            selectedCity = 1;
        else
            set(cityListBox, 'Value', 1);   % даже если городов нет, вернём Value=1
            selectedCity = 0;
        end
    end

    function generateCityRules()
        if cityCounter == 0
            set(statusBar, 'String', 'Нет городов для генерации правил!');
            return;
        end
        % Проверим, что для каждого города и уровня есть хотя бы один вариант
        for i = 1:cityCounter
            for lev = 1:3
                if isempty(cityDefenders{i, lev})
                    set(statusBar, 'String', sprintf('Город #%d: не выбрано ни одного варианта охраны для уровня %s!', i, difficultyLevels{lev}));
                    return;
                end
                % Дополнительно проверим, что индексы не выходят за границы
                if any(cityDefenders{i, lev} > length(difficultyDefenders{lev}))
                    set(statusBar, 'String', sprintf('Город #%d: некорректный индекс варианта охраны для уровня %s!', i, difficultyLevels{lev}));
                    return;
                end
            end
        end

        % Проверим, есть ли уже правило Difficulty в placementRules
        hasDiffRule = false;
        for r = 1:length(placementRules)
            if strcmp(placementRules{r}.name, 'Difficulty')
                hasDiffRule = true;
                break;
            end
        end
        if ~hasDiffRule
            rule.name = 'Difficulty';
            rule.type = '3';
            rule.chance = '100';
            rule.mixedGroups = {'Diff_Easy', '1'; 'Diff_Medium', '1'; 'Diff_Hard', '1'};
            rule.dependant = {};
            rule.exclusive = {};
            placementRules{end+1} = rule;
        end

        % 1. Создаём (или проверяем) Diff_*
        diffGroupNames = {'Diff_Easy', 'Diff_Medium', 'Diff_Hard'};
        for d = 1:3
            if ~any(strcmp(mixedGroups, diffGroupNames{d}))
                mixedGroups{end+1} = diffGroupNames{d};
                groupBuildings{end+1} = [];
            end
        end
        set(groupListBox, 'String', mixedGroups);

        % 2. Генерация MixedGroup для каждого города, уровня сложности и каждого варианта охраны
        for i = 1:cityCounter
            pts = cityPoints{i};  % все точки этого города
            for lev = 1:3
                variantIndices = cityDefenders{i, lev};
                for vIdx = variantIndices
                    defenders = difficultyDefenders{lev}{vIdx};
                    groupName = sprintf('City%d_%s_V%d', i, difficultyLevels{lev}, vIdx);
                    
                    existingIdx = find(strcmp(mixedGroups, groupName), 1);
                    if isempty(existingIdx)
                        mixedGroups{end+1} = groupName;
                        groupBuildings{end+1} = [];
                        existingIdx = length(mixedGroups);
                    end
                    groupBuildings{existingIdx} = [];
                    
                    % Для каждой точки города создаём здание и добавляем в группу
                    for p = 1:size(pts, 1)
                        buildingInfo = struct();
                        buildingInfo.buildingType = 'SmallCity';
                        buildingInfo.buildingName = sprintf('City%d', i);
                        buildingInfo.defenders = defenders;
                        
                        pointCounter = pointCounter + 1;
                        x = pts(p,1);
                        y = pts(p,2);
                        points = [points; x, y, 1];
                        buildingData{pointCounter} = buildingInfo;
                        pointToGroup(pointCounter) = 0;
                        
                        % Скрытые handles
                        pointHandles = [pointHandles; plot(ax, x, y, 'o', 'Visible', 'off')];
                        textHandles = [textHandles; text(ax, x, y, '', 'Visible', 'off')];
                        
                        groupBuildings{existingIdx} = [groupBuildings{existingIdx}, pointCounter];
                    end
                end
            end
        end

        % 3. Генерация Placement Rules
        % Проверяем, есть ли уже правило Difficulty
        hasDiffRule = false;
        for r = 1:length(placementRules)
            if strcmp(placementRules{r}.name, 'Difficulty')
                hasDiffRule = true;
                break;
            end
        end
        if ~hasDiffRule
            rule.name = 'Difficulty';
            rule.type = '3';
            rule.chance = '100';
            rule.mixedGroups = {'Diff_Easy', '1'; 'Diff_Medium', '1'; 'Diff_Hard', '1'};
            rule.dependant = {};
            rule.exclusive = {};
            placementRules{end+1} = rule;
        end

        % Удаляем старые правила городов (имена содержат "City")
        toRemove = false(1, length(placementRules));
        for i = 1:length(placementRules)
            if contains(placementRules{i}.name, 'City')
                toRemove(i) = true;
            end
        end
        placementRules(toRemove) = [];

        for i = 1:cityCounter
            for lev = 1:3
                variantIndices = cityDefenders{i, lev};
                rule.name = sprintf('City%d_%s_Rule', i, difficultyLevels{lev});
                rule.type = '3';
                rule.chance = '100';
                
                % Перечисляем все варианты для этого города и уровня
                mixedGroupList = cell(length(variantIndices), 2);
                for vi = 1:length(variantIndices)
                    groupName = sprintf('City%d_%s_V%d', i, difficultyLevels{lev}, variantIndices(vi));
                    mixedGroupList{vi, 1} = groupName;
                    mixedGroupList{vi, 2} = '1';   % равный множитель
                end
                rule.mixedGroups = mixedGroupList;
                
                rule.dependant = {diffGroupNames{lev}};
                excl = diffGroupNames;
                excl(lev) = [];
                rule.exclusive = excl;
                
                placementRules{end+1} = rule;
            end
        end

        set(groupListBox, 'String', mixedGroups);
        updateGroupBuildingsList();
        updateInfoText();
        set(statusBar, 'String', sprintf('Сгенерированы правила для %d городов (с вариантами охраны)', cityCounter));
    end

    function removePlacementRuleByName(name)
        % Удаляет все правила с указанным именем из placementRules
        toRemove = false(1, length(placementRules));
        for i = 1:length(placementRules)
            if strcmp(placementRules{i}.name, name)
                toRemove(i) = true;
            end
        end
        placementRules(toRemove) = [];
    end

% ========== ФУНКЦИИ УПРАВЛЕНИЯ РЕСУРСНЫМИ СЛОТАМИ ==========

    function toggleResSlotPlaceMode()
        resourceSlotPlaceMode = ~resourceSlotPlaceMode;
        if resourceSlotPlaceMode
            set(resSlotPlaceBtn, 'BackgroundColor', [0.5, 0.8, 1]);
            set(resSlotPlaceStatus, 'String', 'Статус: ВКЛ', 'ForegroundColor', [0, 0.8, 0]);
            if placeMode, placeMode = false; set(placeModeStatus, 'String', 'Статус: ВЫКЛ', 'ForegroundColor', [1, 0, 0]); end
            if resourceMode, resourceMode = false; set(resourceModeStatus, 'String', 'Статус: ВЫКЛ', 'ForegroundColor', [1, 0, 0]); end
            if startPointMode, startPointMode = false; end
            set(ax, 'ButtonDownFcn', @addResSlotPoint);
            set(statusBar, 'String', 'Режим размещения ресурсных слотов включен. Кликните на карту.');
        else
            set(resSlotPlaceBtn, 'BackgroundColor', [0.7, 0.9, 1]);
            set(resSlotPlaceStatus, 'String', 'Статус: ВЫКЛ', 'ForegroundColor', [1, 0, 0]);
            set(ax, 'ButtonDownFcn', []);
            set(statusBar, 'String', 'Режим размещения ресурсных слотов выключен.');
        end
    end

    function addResSlotPoint(~, event)
        if ~resourceSlotPlaceMode, return; end
        clickX = event.IntersectionPoint(1);
        clickY = event.IntersectionPoint(2);
        if clickX < 0 || clickX > mapSize || clickY < 0 || clickY > mapSize, return; end
        x = round(clickX); y = round(clickY);
        x = max(0, min(mapSize, x)); y = max(0, min(mapSize, y));
        
        uniquePts = [];
        uniquePts = addUniqueCoordToList(uniquePts, x, y);
        
        if stepSymmetryEnabled
            curX = x; curY = y;
            if symXEnabled, curX = mapSize - curX; end
            if symYEnabled, curY = mapSize - curY; end
            if symDiag1Enabled, tmp = curX; curX = curY; curY = tmp; end
            if symDiag2Enabled, tmp = curX; curX = mapSize - curY; curY = mapSize - tmp; end
            if ~(curX == x && curY == y)
                uniquePts = addUniqueCoordToList(uniquePts, curX, curY);
            end
        else
            if symXEnabled, uniquePts = addUniqueCoordToList(uniquePts, mapSize - x, y); end
            if symYEnabled, uniquePts = addUniqueCoordToList(uniquePts, x, mapSize - y); end
            if symXEnabled && symYEnabled, uniquePts = addUniqueCoordToList(uniquePts, mapSize - x, mapSize - y); end
            if symDiag1Enabled, uniquePts = addUniqueCoordToList(uniquePts, y, x); end
            if symDiag2Enabled, uniquePts = addUniqueCoordToList(uniquePts, mapSize - y, mapSize - x); end
            if symDiag1Enabled && symDiag2Enabled, uniquePts = addUniqueCoordToList(uniquePts, mapSize - x, mapSize - y); end
            if symXEnabled && symYEnabled && symDiag1Enabled && symDiag2Enabled
                uniquePts = addUniqueCoordToList(uniquePts, mapSize - y, x);
                uniquePts = addUniqueCoordToList(uniquePts, y, mapSize - x);
            end
        end

        if rotationSymmetryEnabled && playerCount >= 2
            center = mapSize/2; dx = x - center; dy = y - center;
            angle = 2 * pi / playerCount;
            for k = 1:(playerCount - 1)
                rotAngle = k * angle;
                newDx = dx * cos(rotAngle) - dy * sin(rotAngle);
                newDy = dx * sin(rotAngle) + dy * cos(rotAngle);
                newX = round(center + newDx); newY = round(center + newDy);
                if newX >= 0 && newX <= mapSize && newY >= 0 && newY <= mapSize
                    uniquePts = addUniqueCoordToList(uniquePts, newX, newY);
                end
            end
        end
        
        % Группировка аналогично городам
        if any([symXEnabled, symYEnabled, symDiag1Enabled, symDiag2Enabled, rotationSymmetryEnabled])
            resourceSlotCounter = resourceSlotCounter + 1;
            resourceSlotPoints{resourceSlotCounter} = uniquePts;
            resourceSlotSizes{resourceSlotCounter} = [];
            resourceSlotHandles{resourceSlotCounter} = [];
            resourceSlotTextHandles{resourceSlotCounter} = [];
            for i = 1:size(uniquePts, 1)
                h = plot(ax, uniquePts(i,1), uniquePts(i,2), 'd', ...
                         'MarkerSize', 12, 'MarkerFaceColor', [0.9, 0.9, 0.4], ...
                         'MarkerEdgeColor', 'k', 'LineWidth', 2, ...
                         'Tag', sprintf('resslot_%d', resourceSlotCounter));
                resourceSlotHandles{resourceSlotCounter} = [resourceSlotHandles{resourceSlotCounter}; h];
                t = text(ax, uniquePts(i,1)+3, uniquePts(i,2)+3, sprintf('RS%d', resourceSlotCounter), ...
                         'FontSize', 8, 'FontWeight', 'bold', 'Color', [0.6, 0.6, 0]);
                resourceSlotTextHandles{resourceSlotCounter} = [resourceSlotTextHandles{resourceSlotCounter}; t];
            end
        else
            for i = 1:size(uniquePts, 1)
                resourceSlotCounter = resourceSlotCounter + 1;
                resourceSlotPoints{resourceSlotCounter} = uniquePts(i,:);
                resourceSlotSizes{resourceSlotCounter} = [];
                h = plot(ax, uniquePts(i,1), uniquePts(i,2), 'd', ...
                         'MarkerSize', 12, 'MarkerFaceColor', [0.9, 0.9, 0.4], ...
                         'MarkerEdgeColor', 'k', 'LineWidth', 2, ...
                         'Tag', sprintf('resslot_%d', resourceSlotCounter));
                resourceSlotHandles{resourceSlotCounter} = h;
                t = text(ax, uniquePts(i,1)+3, uniquePts(i,2)+3, sprintf('RS%d', resourceSlotCounter), ...
                         'FontSize', 8, 'FontWeight', 'bold', 'Color', [0.6, 0.6, 0]);
                resourceSlotTextHandles{resourceSlotCounter} = t;
            end
        end
        
        updateResSlotList();
        set(ax, 'XLim', [0, mapSize], 'YLim', [0, mapSize]);
        set(ax, 'XLimMode', 'manual', 'YLimMode', 'manual');
    end

    function updateResSlotList()
        if resourceSlotCounter == 0
            set(resSlotListBox, 'String', {'(нет слотов)'});
            set(resSlotInfoText, 'String', 'Слотов: 0');
        else
            items = cell(resourceSlotCounter, 1);
            for i = 1:resourceSlotCounter
                pts = resourceSlotPoints{i};
                numPts = size(pts, 1);
                if numPts == 1
                    coordStr = sprintf('(%d, %d)', pts(1,1), pts(1,2));
                else
                    coordStr = sprintf('(%d точек)', numPts);
                end
                szStr = '';
                if ~isempty(resourceSlotSizes{i})
                    szStr = sprintf(' [размеры: %s]', num2str(resourceSlotSizes{i}));
                else
                    szStr = ' [размеры не заданы]';
                end
                items{i} = sprintf('#%d: %s%s', i, coordStr, szStr);
            end
            set(resSlotListBox, 'String', items);
            set(resSlotInfoText, 'String', sprintf('Слотов: %d', resourceSlotCounter));
            if selectedResourceSlot > resourceSlotCounter, selectedResourceSlot = max(1, resourceSlotCounter); end
            curVal = get(resSlotListBox, 'Value');
            if isempty(curVal) || any(curVal > resourceSlotCounter)
                set(resSlotListBox, 'Value', max(1, resourceSlotCounter));
            end
        end
    end

    function selectResSlotFromList()
        sel = get(resSlotListBox, 'Value');
        if isempty(sel), return; end
        if ~isempty(sel) && sel <= resourceSlotCounter
            selectedResourceSlot = sel;
            set(statusBar, 'String', sprintf('Выбран ресурсный слот #%d', sel));
        end
    end

    function assignResSlotSizes()
        if selectedResourceSlot < 1 || selectedResourceSlot > resourceSlotCounter
            set(statusBar, 'String', 'Сначала выберите слот из списка!');
            return;
        end
        dlg = dialog('Name', sprintf('Размеры залежи для слота #%d', selectedResourceSlot), ...
                     'Position', [400, 400, 250, 250], 'WindowStyle', 'modal');
        uicontrol('Parent', dlg, 'Style', 'text', 'String', 'Выберите размеры (Ctrl+Click):', ...
                  'FontSize', 10, 'Position', [20, 200, 210, 20]);
        sizesList = {'3','4','5','6','7','8','9','10','11','12'};
        lb = uicontrol('Parent', dlg, 'Style', 'listbox', ...
                       'String', sizesList, 'Position', [20, 60, 210, 130], ...
                       'Max', 2, 'Min', 0);
        if ~isempty(resourceSlotSizes{selectedResourceSlot})
            curSizes = resourceSlotSizes{selectedResourceSlot};
            vals = find(ismember(3:12, curSizes));
            set(lb, 'Value', vals);
        end
        uicontrol('Parent', dlg, 'Style', 'pushbutton', 'String', 'Сохранить', ...
                  'Position', [40, 20, 80, 30], 'Callback', @(~,~) saveSizes());
        uicontrol('Parent', dlg, 'Style', 'pushbutton', 'String', 'Отмена', ...
                  'Position', [140, 20, 80, 30], 'Callback', @(~,~) delete(dlg));
        function saveSizes()
            sel = get(lb, 'Value');
            resourceSlotSizes{selectedResourceSlot} = sel + 2;  % 3..12
            delete(dlg);
            updateResSlotList();
            set(statusBar, 'String', sprintf('Размеры для слота #%d заданы: %s', selectedResourceSlot, num2str(resourceSlotSizes{selectedResourceSlot})));
        end
    end

    function deleteResSlot()
        if selectedResourceSlot < 1 || selectedResourceSlot > resourceSlotCounter
            set(statusBar, 'String', 'Сначала выберите слот!');
            return;
        end
        if ~isempty(resourceSlotHandles{selectedResourceSlot})
            for h = resourceSlotHandles{selectedResourceSlot}'
                if ishandle(h), delete(h); end
            end
        end
        if ~isempty(resourceSlotTextHandles{selectedResourceSlot})
            for t = resourceSlotTextHandles{selectedResourceSlot}'
                if ishandle(t), delete(t); end
            end
        end
        resourceSlotPoints(selectedResourceSlot) = [];
        resourceSlotHandles(selectedResourceSlot) = [];
        resourceSlotTextHandles(selectedResourceSlot) = [];
        resourceSlotSizes(selectedResourceSlot) = [];
        resourceSlotCounter = resourceSlotCounter - 1;
        if selectedResourceSlot > resourceSlotCounter, selectedResourceSlot = max(1, resourceSlotCounter); end
        updateResSlotList();
    end

    function generateResourceRules()
    if resourceSlotCounter == 0
        set(statusBar, 'String', 'Нет ресурсных слотов для генерации!');
        return;
    end
    for i = 1:resourceSlotCounter
        if isempty(resourceSlotSizes{i})
            set(statusBar, 'String', sprintf('Слот #%d: не выбраны размеры залежи!', i));
            return;
        end
    end

    % Создаём отдельную группу ресурсов для каждого слота и размера
    for i = 1:resourceSlotCounter
        pts = resourceSlotPoints{i};  % координаты в редакторной сетке (0..mapSize)
        sizes = resourceSlotSizes{i};
        for s = sizes
            groupName = sprintf('ResSlot%d_Size%d', i, s);
            existingIdx = find(strcmp(resourceGroups, groupName), 1);
            if isempty(existingIdx)
                resourceGroups{end+1} = groupName;
                resourceGroupData{end+1} = [];
                resourceGroupNames{end+1} = sprintf('Timonium Slot %d (Size %d)', i, s);
                existingIdx = length(resourceGroups);
            end
            resourceGroupData{existingIdx} = [];
            
            % Получаем размеры залежи в редакторных координатах
            resData = getResourceData(s);
            pw_editor = resData.patchWidth / SCALE_COORD;
            ph_editor = resData.patchHeight / SCALE_COORD;
            
            for p = 1:size(pts, 1)
                % Центр залежи в редакторных координатах
                cx = pts(p,1);
                cy = pts(p,2);
                % Вычисляем левый верхний угол
                left = cx - pw_editor / 2;
                top = cy - ph_editor / 2;
                % Округляем до целых (для сетки)
                left = round(left);
                top = round(top);
                % Проверка границ
                if left < 0 || left > mapSize || top < 0 || top > mapSize
                    set(statusBar, 'String', sprintf('Слот #%d: точка (%d,%d) выходит за границы при размере %d', i, cx, cy, s));
                    return;
                end
                
                resourceCounter = resourceCounter + 1;
                % Добавляем в resourcePoints (редакторные координаты)
                resourcePoints = [resourcePoints; left, top, s, s, existingIdx];
                resourceHandles = [resourceHandles; plot(ax, left, top, 'd', 'Visible', 'off')];
                resourceTextHandles = [resourceTextHandles; text(ax, left, top, '', 'Visible', 'off')];
                resourceGroupData{existingIdx} = [resourceGroupData{existingIdx}, resourceCounter];
            end
        end
    end

    % Удаляем старые правила ресурсных слотов
    toRemove = false(1, length(placementRules));
    for i = 1:length(placementRules)
        if contains(placementRules{i}.name, 'ResSlot')
            toRemove(i) = true;
        end
    end
    placementRules(toRemove) = [];

    % Генерируем Placement Rules для ресурсов
    for i = 1:resourceSlotCounter
        sizes = resourceSlotSizes{i};
        rule.name = sprintf('ResSlot%d_Rule', i);
        rule.type = '3';
        rule.chance = '100';
        rule.mixedGroups = cell(length(sizes), 2);
        for si = 1:length(sizes)
            groupName = sprintf('ResSlot%d_Size%d', i, sizes(si));
            rule.mixedGroups{si, 1} = groupName;
            rule.mixedGroups{si, 2} = '1';
        end
        rule.dependant = {};
        rule.exclusive = {};
        placementRules{end+1} = rule;
    end

    updateResourceList();
    set(resourceGroupListBox, 'String', resourceGroups);
    set(statusBar, 'String', sprintf('Сгенерированы правила для %d ресурсных слотов', resourceSlotCounter));
end

% ========== ФУНКЦИИ УПРАВЛЕНИЯ СЛОТАМИ МАЛЫХ ЗДАНИЙ ==========

    function toggleSlotPlaceMode()
        buildingSlotPlaceMode = ~buildingSlotPlaceMode;
        if buildingSlotPlaceMode
            set(slotPlaceBtn, 'BackgroundColor', [0.5, 0.8, 1]);
            set(slotPlaceStatus, 'String', 'Статус: ВКЛ', 'ForegroundColor', [0, 0.8, 0]);
            if placeMode, placeMode = false; set(placeModeStatus, 'String', 'Статус: ВЫКЛ', 'ForegroundColor', [1, 0, 0]); end
            if resourceMode, resourceMode = false; set(resourceModeStatus, 'String', 'Статус: ВЫКЛ', 'ForegroundColor', [1, 0, 0]); end
            if startPointMode, startPointMode = false; end
            set(ax, 'ButtonDownFcn', @addBuildingSlotPoint);
            set(statusBar, 'String', 'Режим размещения слотов малых зданий включен. Кликните на карту.');
        else
            set(slotPlaceBtn, 'BackgroundColor', [0.7, 0.9, 1]);
            set(slotPlaceStatus, 'String', 'Статус: ВЫКЛ', 'ForegroundColor', [1, 0, 0]);
            set(ax, 'ButtonDownFcn', []);
            set(statusBar, 'String', 'Режим размещения слотов малых зданий выключен.');
        end
    end

    function addBuildingSlotPoint(~, event)
        if ~buildingSlotPlaceMode, return; end
        clickX = event.IntersectionPoint(1);
        clickY = event.IntersectionPoint(2);
        if clickX < 0 || clickX > mapSize || clickY < 0 || clickY > mapSize, return; end
        x = round(clickX); y = round(clickY);
        x = max(0, min(mapSize, x)); y = max(0, min(mapSize, y));
        
        uniquePts = [];
        uniquePts = addUniqueCoordToList(uniquePts, x, y);
        
        if stepSymmetryEnabled
            curX = x; curY = y;
            if symXEnabled, curX = mapSize - curX; end
            if symYEnabled, curY = mapSize - curY; end
            if symDiag1Enabled, tmp = curX; curX = curY; curY = tmp; end
            if symDiag2Enabled, tmp = curX; curX = mapSize - curY; curY = mapSize - tmp; end
            if ~(curX == x && curY == y)
                uniquePts = addUniqueCoordToList(uniquePts, curX, curY);
            end
        else
            if symXEnabled, uniquePts = addUniqueCoordToList(uniquePts, mapSize - x, y); end
            if symYEnabled, uniquePts = addUniqueCoordToList(uniquePts, x, mapSize - y); end
            if symXEnabled && symYEnabled, uniquePts = addUniqueCoordToList(uniquePts, mapSize - x, mapSize - y); end
            if symDiag1Enabled, uniquePts = addUniqueCoordToList(uniquePts, y, x); end
            if symDiag2Enabled, uniquePts = addUniqueCoordToList(uniquePts, mapSize - y, mapSize - x); end
            if symDiag1Enabled && symDiag2Enabled, uniquePts = addUniqueCoordToList(uniquePts, mapSize - x, mapSize - y); end
            if symXEnabled && symYEnabled && symDiag1Enabled && symDiag2Enabled
                uniquePts = addUniqueCoordToList(uniquePts, mapSize - y, x);
                uniquePts = addUniqueCoordToList(uniquePts, y, mapSize - x);
            end
        end

        if rotationSymmetryEnabled && playerCount >= 2
            center = mapSize/2; dx = x - center; dy = y - center;
            angle = 2 * pi / playerCount;
            for k = 1:(playerCount - 1)
                rotAngle = k * angle;
                newDx = dx * cos(rotAngle) - dy * sin(rotAngle);
                newDy = dx * sin(rotAngle) + dy * cos(rotAngle);
                newX = round(center + newDx); newY = round(center + newDy);
                if newX >= 0 && newX <= mapSize && newY >= 0 && newY <= mapSize
                    uniquePts = addUniqueCoordToList(uniquePts, newX, newY);
                end
            end
        end
        
        % Группировка аналогично городам
        if any([symXEnabled, symYEnabled, symDiag1Enabled, symDiag2Enabled, rotationSymmetryEnabled])
            buildingSlotCounter = buildingSlotCounter + 1;
            buildingSlots{buildingSlotCounter} = uniquePts;
            buildingSlotHandles{buildingSlotCounter} = [];
            buildingSlotTextHandles{buildingSlotCounter} = [];
            for i = 1:size(uniquePts, 1)
                h = plot(ax, uniquePts(i,1), uniquePts(i,2), '^', ...
                         'MarkerSize', 10, 'MarkerFaceColor', [1, 0.7, 0.7], ...
                         'MarkerEdgeColor', 'k', 'LineWidth', 1.5, ...
                         'Tag', sprintf('bldslot_%d', buildingSlotCounter));
                buildingSlotHandles{buildingSlotCounter} = [buildingSlotHandles{buildingSlotCounter}; h];
                t = text(ax, uniquePts(i,1)+3, uniquePts(i,2)+3, sprintf('B%d', buildingSlotCounter), ...
                         'FontSize', 8, 'FontWeight', 'bold', 'Color', [0.8, 0, 0]);
                buildingSlotTextHandles{buildingSlotCounter} = [buildingSlotTextHandles{buildingSlotCounter}; t];
            end
            buildingSlotDefenders{buildingSlotCounter, 1} = [];
            buildingSlotDefenders{buildingSlotCounter, 2} = [];
            buildingSlotDefenders{buildingSlotCounter, 3} = [];
        else
            for i = 1:size(uniquePts, 1)
                buildingSlotCounter = buildingSlotCounter + 1;
                buildingSlots{buildingSlotCounter} = uniquePts(i,:);
                h = plot(ax, uniquePts(i,1), uniquePts(i,2), '^', ...
                         'MarkerSize', 10, 'MarkerFaceColor', [1, 0.7, 0.7], ...
                         'MarkerEdgeColor', 'k', 'LineWidth', 1.5, ...
                         'Tag', sprintf('bldslot_%d', buildingSlotCounter));
                buildingSlotHandles{buildingSlotCounter} = h;
                t = text(ax, uniquePts(i,1)+3, uniquePts(i,2)+3, sprintf('B%d', buildingSlotCounter), ...
                         'FontSize', 8, 'FontWeight', 'bold', 'Color', [0.8, 0, 0]);
                buildingSlotTextHandles{buildingSlotCounter} = t;
                buildingSlotDefenders{buildingSlotCounter, 1} = [];
                buildingSlotDefenders{buildingSlotCounter, 2} = [];
                buildingSlotDefenders{buildingSlotCounter, 3} = [];
            end
        end
        
        updateBuildingSlotList();
        set(ax, 'XLim', [0, mapSize], 'YLim', [0, mapSize]);
        set(ax, 'XLimMode', 'manual', 'YLimMode', 'manual');
    end

    function updateBuildingSlotList()
        if buildingSlotCounter == 0
            set(buildingSlotListBox, 'String', {'(нет слотов)'});
            set(slotInfoTextH, 'String', sprintf('Слотов: %d', buildingSlotCounter));
        else
            items = cell(buildingSlotCounter, 1);
            for i = 1:buildingSlotCounter
                pts = buildingSlots{i};
                numPts = size(pts, 1);
                if numPts == 1
                    coordStr = sprintf('(%d, %d)', pts(1,1), pts(1,2));
                else
                    coordStr = sprintf('(%d точек)', numPts);
                end
                easyCnt = length(buildingSlotDefenders{i, 1});
                medCnt  = length(buildingSlotDefenders{i, 2});
                hardCnt = length(buildingSlotDefenders{i, 3});
                if easyCnt>0 && medCnt>0 && hardCnt>0
                    guardStr = sprintf('[E:%d/M:%d/H:%d]', easyCnt, medCnt, hardCnt);
                elseif easyCnt>0 || medCnt>0 || hardCnt>0
                    guardStr = sprintf('[частично E:%d/M:%d/H:%d]', easyCnt, medCnt, hardCnt);
                else
                    guardStr = '[без охраны]';
                end
                items{i} = sprintf('#%d: %s %s', i, coordStr, guardStr);
            end
            set(buildingSlotListBox, 'String', items);
            set(slotInfoTextH, 'String', sprintf('Слотов: %d', buildingSlotCounter));
            if selectedBuildingSlot > buildingSlotCounter, selectedBuildingSlot = max(1, buildingSlotCounter); end
            curVal = get(buildingSlotListBox, 'Value');
            if isempty(curVal) || any(curVal > buildingSlotCounter)
                set(buildingSlotListBox, 'Value', max(1, buildingSlotCounter));
            end
        end
    end

    function selectBuildingSlotFromList()
        sel = get(buildingSlotListBox, 'Value');
        if isempty(sel), return; end
        if ~isempty(sel) && sel <= buildingSlotCounter
            selectedBuildingSlot = sel;
            set(statusBar, 'String', sprintf('Выбран слот #%d', sel));
        end
    end

    function assignSlotDefenders()
        if selectedBuildingSlot < 1 || selectedBuildingSlot > buildingSlotCounter
            set(statusBar, 'String', 'Сначала выберите слот из списка!');
            return;
        end
        dlg = dialog('Name', sprintf('Охрана слота #%d', selectedBuildingSlot), ...
                     'Position', [400, 300, 450, 420], 'WindowStyle', 'modal');
        uicontrol('Parent', dlg, 'Style', 'text', ...
                  'String', 'Выберите варианты охраны (Ctrl+Click для нескольких):', ...
                  'FontSize', 10, 'FontWeight', 'bold', ...
                  'Position', [15, 380, 420, 25]);
        
        listboxes = gobjects(1,3);
        textY = [365, 265, 165];
        listY = [280, 180, 80];
        for lev = 1:3
            uicontrol('Parent', dlg, 'Style', 'text', 'String', difficultyLevels{lev}, ...
                      'Position', [20, textY(lev), 50, 20]);
            variants = difficultyDefenders{lev};
            if isempty(variants)
                items = {'(нет вариантов)'};
            else
                items = cell(1, length(variants));
                for v = 1:length(variants)
                    if isempty(variants{v})
                        items{v} = sprintf('%d: (пусто)', v);
                    else
                        items{v} = sprintf('%d: %s', v, strjoin(variants{v}, ', '));
                    end
                end
            end
            listboxes(lev) = uicontrol('Parent', dlg, 'Style', 'listbox', ...
                                       'String', items, ...
                                       'Position', [80, listY(lev), 280, 80], ...
                                       'Max', 2, 'Min', 0);
            if ~isempty(buildingSlotDefenders{selectedBuildingSlot, lev})
                validIdx = buildingSlotDefenders{selectedBuildingSlot, lev};
                if ~isempty(variants) && all(validIdx >= 1) && all(validIdx <= length(variants))
                    set(listboxes(lev), 'Value', validIdx);
                else
                    buildingSlotDefenders{selectedBuildingSlot, lev} = [];
                    updateBuildingSlotList();
                end
            end
            uicontrol('Parent', dlg, 'Style', 'pushbutton', 'String', '+', ...
                      'Position', [370, listY(lev)+55, 30, 22], ...
                      'TooltipString', 'Создать новый вариант', ...
                      'Callback', @(~,~) createAndSelectVariant(lev, listboxes(lev)));
        end
        
        uicontrol('Parent', dlg, 'Style', 'pushbutton', 'String', 'Сохранить', ...
                  'Position', [140, 30, 100, 40], ...
                  'Callback', @(~,~) saveSlotDef());
        uicontrol('Parent', dlg, 'Style', 'pushbutton', 'String', 'Отмена', ...
                  'Position', [260, 30, 100, 40], ...
                  'Callback', @(~,~) delete(dlg));
        
        function createAndSelectVariant(lev, lb)
            newIdx = length(difficultyDefenders{lev}) + 1;
            difficultyDefenders{lev}{newIdx} = {};
            openDefenderEditor(lev, newIdx);
            refreshVariantList(lev);
            updateUnusedPopups();
            variants = difficultyDefenders{lev};
            items = cell(1, length(variants));
            for v = 1:length(variants)
                if isempty(variants{v})
                    items{v} = sprintf('%d: (пусто)', v);
                else
                    items{v} = sprintf('%d: %s', v, strjoin(variants{v}, ', '));
                end
            end
            set(lb, 'String', items);
            set(lb, 'Value', newIdx);
        end
        
        function saveSlotDef()
            for lev = 1:3
                sel = get(listboxes(lev), 'Value');
                if isempty(difficultyDefenders{lev})
                    buildingSlotDefenders{selectedBuildingSlot, lev} = [];
                else
                    valid = sel(sel >= 1 & sel <= length(difficultyDefenders{lev}));
                    buildingSlotDefenders{selectedBuildingSlot, lev} = valid(:)';
                end
            end
            delete(dlg);
            updateBuildingSlotList();
            set(statusBar, 'String', sprintf('Охрана для слота #%d назначена', selectedBuildingSlot));
        end
    end

    function deleteBuildingSlot()
        if selectedBuildingSlot < 1 || selectedBuildingSlot > buildingSlotCounter
            set(statusBar, 'String', 'Сначала выберите слот!');
            return;
        end
        if ~isempty(buildingSlotHandles{selectedBuildingSlot})
            for h = buildingSlotHandles{selectedBuildingSlot}'
                if ishandle(h), delete(h); end
            end
        end
        if ~isempty(buildingSlotTextHandles{selectedBuildingSlot})
            for t = buildingSlotTextHandles{selectedBuildingSlot}'
                if ishandle(t), delete(t); end
            end
        end
        buildingSlots(selectedBuildingSlot) = [];
        buildingSlotHandles(selectedBuildingSlot) = [];
        buildingSlotTextHandles(selectedBuildingSlot) = [];
        buildingSlotDefenders(selectedBuildingSlot, :) = [];
        buildingSlotCounter = buildingSlotCounter - 1;
        if selectedBuildingSlot > buildingSlotCounter, selectedBuildingSlot = max(1, buildingSlotCounter); end
        updateBuildingSlotList();
    end

    function generateSlotRules()
    % Проверка выбраны ли типы
    selTypeIndices = get(buildingTypeListBox, 'Value');
    if isempty(selTypeIndices)
        set(statusBar, 'String', 'Выберите хотя бы один тип здания!');
        return;
    end
    numStandard = size(buildingTypes, 1);
    selTypeIndices = get(buildingPopup, 'Value');
    
    % Убедимся, что это скаляр
    if ~isscalar(selTypeIndices)
        set(statusBar, 'String', 'Ошибка: выберите один тип здания');
        return;
    end
    
    if selTypeIndices >= 1 && selTypeIndices <= numStandard
        % Выбран стандартный тип
        availableTypes = buildingTypes(selTypeIndices, 1);
    elseif selTypeIndices > numStandard
        % Выбран кастомный тип
        customIdx = selTypeIndices - numStandard;
        if customIdx >= 1 && customIdx <= length(customBuildingTypes)
            availableTypes = customBuildingTypes{customIdx};
        else
            set(statusBar, 'String', 'Ошибка: выбран неверный кастомный тип');
            return;
        end
    else
        set(statusBar, 'String', 'Ошибка: неверный индекс типа');
        return;
    end
    % Убираем возможные дубликаты (на случай, если кастомный тип совпал с выбранным)
    availableTypes = unique(availableTypes, 'stable');
    k = length(availableTypes);
    if k > 5
        set(statusBar, 'String', 'Максимум 5 типов зданий для перестановок.');
        return;
    end
    
    n = buildingSlotCounter;
    if n == 0
        set(statusBar, 'String', 'Нет слотов для генерации правил!');
        return;
    end
    % Проверка охраны
    for i = 1:n
        for lev = 1:3
            if isempty(buildingSlotDefenders{i, lev})
                set(statusBar, 'String', sprintf('Слот #%d: не назначена охрана для уровня %s!', i, difficultyLevels{lev}));
                return;
            end
        end
    end

    % Создаём/проверяем Diff_*
    diffGroupNames = {'Diff_Easy', 'Diff_Medium', 'Diff_Hard'};
    for d = 1:3
        if ~any(strcmp(mixedGroups, diffGroupNames{d}))
            mixedGroups{end+1} = diffGroupNames{d};
            groupBuildings{end+1} = [];
        end
    end
    set(groupListBox, 'String', mixedGroups);

    % Генерация MixedGroup для всех комбинаций (слот, тип, уровень, вариант)
    for slotIdx = 1:n
        pts = buildingSlots{slotIdx};
        for lev = 1:3
            variantIndices = buildingSlotDefenders{slotIdx, lev};
            for vIdx = variantIndices
                defenders = difficultyDefenders{lev}{vIdx};
                for typeIdx = 1:k
                    bldType = availableTypes{typeIdx};
                    groupName = sprintf('Slot%d_%s_%s_V%d', slotIdx, bldType, difficultyLevels{lev}, vIdx);
                    existingIdx = find(strcmp(mixedGroups, groupName), 1);
                    if isempty(existingIdx)
                        mixedGroups{end+1} = groupName;
                        groupBuildings{end+1} = [];
                        existingIdx = length(mixedGroups);
                    end
                    groupBuildings{existingIdx} = [];
                    for p = 1:size(pts, 1)
                        buildingInfo = struct();
                        buildingInfo.buildingType = bldType;
                        buildingInfo.buildingName = sprintf('Slot%d_%s', slotIdx, bldType);
                        buildingInfo.defenders = defenders;
                        
                        pointCounter = pointCounter + 1;
                        x = pts(p,1); y = pts(p,2);
                        points = [points; x, y, 1];
                        buildingData{pointCounter} = buildingInfo;
                        pointToGroup(pointCounter) = 0;
                        
                        pointHandles = [pointHandles; plot(ax, x, y, 'o', 'Visible', 'off')];
                        textHandles = [textHandles; text(ax, x, y, '', 'Visible', 'off')];
                        
                        groupBuildings{existingIdx} = [groupBuildings{existingIdx}, pointCounter];
                    end
                end
            end
        end
    end

    % Проверяем правило Difficulty
    hasDiffRule = any(strcmp('Difficulty', cellfun(@(x) x.name, placementRules, 'UniformOutput', false)));
    if ~hasDiffRule
        rule = struct('name', 'Difficulty', 'type', '3', 'chance', '100', ...
            'mixedGroups', {{'Diff_Easy', '1'; 'Diff_Medium', '1'; 'Diff_Hard', '1'}}, ...
            'dependant', {{}}, 'exclusive', {{}});
        placementRules{end+1} = rule;
    end

    % Удаляем старые правила слотов (имена содержат 'Slot')
    toRemove = false(1, length(placementRules));
    for i = 1:length(placementRules)
        if contains(placementRules{i}.name, 'Slot')
            toRemove(i) = true;
        end
    end
    placementRules(toRemove) = [];

    % Генерация Placement Rules
    for lev = 1:3
        % Разбиваем слоты на полные группы по k
        numFullGroups = floor(n / k);
        
        % Обрабатываем полные группы
        for groupIdx = 1:numFullGroups
            groupStart = (groupIdx-1)*k + 1;
            groupSlots = groupStart : groupStart + k - 1;
            % Рекурсивно строим цепочку правил
            addPermutationRules(lev, groupSlots, 1, {}, availableTypes, diffGroupNames);
        end
        
        % Оставшиеся слоты (n не кратно k)
        remainingStart = numFullGroups * k + 1;
        for slotIdx = remainingStart : n
            slotDefs = buildingSlotDefenders{slotIdx, lev};
            % Собираем MixedGroup для всех типов и вариантов охраны
            mixedList = {};
            for typeIdx = 1:k
                bldType = availableTypes{typeIdx};
                for vIdx = slotDefs
                    gName = sprintf('Slot%d_%s_%s_V%d', slotIdx, bldType, difficultyLevels{lev}, vIdx);
                    mixedList{end+1, 1} = gName;
                    mixedList{end, 2} = '1';
                end
            end
            rule.name = sprintf('Slot%d_%s_Indep', slotIdx, difficultyLevels{lev});
            rule.type = '3';
            rule.chance = '100';
            rule.mixedGroups = mixedList;
            rule.dependant = {diffGroupNames{lev}};
            excl = diffGroupNames;
            excl(lev) = [];
            rule.exclusive = excl;
            placementRules{end+1} = rule;
        end
    end

    set(groupListBox, 'String', mixedGroups);
    updateGroupBuildingsList();
    updateInfoText();
    set(statusBar, 'String', sprintf('Сгенерированы правила перестановок для %d слотов (k=%d)', n, k));
end

function addPermutationRules(lev, slotIndices, depth, prevAssignedTypes, availableTypes, diffGroupNames)
    currentSlot = slotIndices(depth);
    k = length(availableTypes);
    
    % Разрешённые типы
    if isempty(prevAssignedTypes)
        allowedTypes = 1:k;
    else
        usedTypes = zeros(1, length(prevAssignedTypes));
        for p = 1:length(prevAssignedTypes)
            usedTypes(p) = find(strcmp(availableTypes, prevAssignedTypes{p}));
        end
        allowedTypes = setdiff(1:k, usedTypes);
    end
    
    % Собираем MixedGroup для всех разрешённых типов
    mixedList = {};
    for t = allowedTypes
        bldType = availableTypes{t};
        slotDefs = buildingSlotDefenders{currentSlot, lev};
        for vIdx = slotDefs
            gName = sprintf('Slot%d_%s_%s_V%d', currentSlot, bldType, difficultyLevels{lev}, vIdx);
            mixedList{end+1, 1} = gName;
            mixedList{end, 2} = '1';
        end
    end
    
    % Зависимости
    deps = {diffGroupNames{lev}};
    for p = 1:length(prevAssignedTypes)
        prevSlot = slotIndices(p);
        prevType = prevAssignedTypes{p};
        prevSlotDefs = buildingSlotDefenders{prevSlot, lev};
        for pv = 1:length(prevSlotDefs)
            depGroup = sprintf('Slot%d_%s_%s_V%d', prevSlot, prevType, difficultyLevels{lev}, prevSlotDefs(pv));
            deps{end+1} = depGroup;
        end
    end
    
    % Исключения
    excl = diffGroupNames;
    excl(lev) = [];
    
    % Уникальное имя правила
    if isempty(prevAssignedTypes)
        typeChain = '';
    else
        typeChain = ['_' strjoin(prevAssignedTypes, '_')];
    end
    rule.name = sprintf('Slot%d_Chain_%s%s', currentSlot, difficultyLevels{lev}, typeChain);
    rule.type = '3';
    rule.chance = '100';
    rule.mixedGroups = mixedList;
    rule.dependant = deps;
    rule.exclusive = excl;
    placementRules{end+1} = rule;
    
    % Рекурсия для следующего слота
    if depth < length(slotIndices)
        for t = allowedTypes
            newAssigned = [prevAssignedTypes, availableTypes(t)];
            addPermutationRules(lev, slotIndices, depth+1, newAssigned, availableTypes, diffGroupNames);
        end
    end
end

% ========== ФУНКЦИИ ДЛЯ UNUSED STARTS ==========

    function updateUnusedPopups()
        for lev = 1:3
            variants = difficultyDefenders{lev};
            if isempty(variants)
                set(unusedPopups(lev), 'String', {'(нет вариантов)'}, 'Value', 1);
            else
                items = cell(1, length(variants)+1);
                items{1} = '(не выбрано)';
                for v = 1:length(variants)
                    if isempty(variants{v})
                        items{v+1} = sprintf('%d: (пусто)', v);
                    else
                        items{v+1} = sprintf('%d: %s', v, strjoin(variants{v}, ', '));
                    end
                end
                set(unusedPopups(lev), 'String', items);
                if unusedStartDefenders(lev) > 0 && unusedStartDefenders(lev) <= length(variants)
                    set(unusedPopups(lev), 'Value', unusedStartDefenders(lev)+1);
                else
                    set(unusedPopups(lev), 'Value', 1);
                end
            end
        end
        updateUnusedStatus();
    end

    function unusedDefenderChanged(lev)
        % просто обновляем временный выбор, сохранение будет по кнопке
        % но можно и сразу сохранять (упростим)
        val = get(unusedPopups(lev), 'Value') - 1; % 0 означает (не выбрано)
        variants = difficultyDefenders{lev};
        if val >= 1 && val <= length(variants)
            unusedStartDefenders(lev) = val;
        else
            unusedStartDefenders(lev) = 0;
        end
        updateUnusedStatus();
    end

    function saveUnusedDefenders()
        updateUnusedStatus();
        generateUnusedStartGroups();  % <-- создаём/обновляем MixedGroup
        set(statusBar, 'String', 'Выбор охраны для Unused starts сохранён.');
    end

    function updateUnusedStatus()
        parts = {};
        for lev = 1:3
            if unusedStartDefenders(lev) > 0
                parts{end+1} = sprintf('%s: вариант %d', difficultyLevels{lev}, unusedStartDefenders(lev));
            end
        end
        if isempty(parts)
            set(unusedStatusText, 'String', 'Охрана не назначена');
        else
            set(unusedStatusText, 'String', ['Назначено: ' strjoin(parts, ', ')]);
        end
    end

    function generateUnusedStartGroups()
        % Удаляем старые группы Unused_start_*
        patterns = {'Unused_start_Easy', 'Unused_start_Medium', 'Unused_start_Hard'};
        for i = 1:length(patterns)
            idx = find(strcmp(mixedGroups, patterns{i}), 1);
            if ~isempty(idx)
                % Удаляем здания из группы (обычно одно)
                if ~isempty(groupBuildings{idx})
                    removePointByIndex(groupBuildings{idx}(1));
                end
                mixedGroups(idx) = [];
                groupBuildings(idx) = [];
            end
        end

        for lev = 1:3
            if unusedStartDefenders(lev) > 0
                defIdx = unusedStartDefenders(lev);
                defenders = difficultyDefenders{lev}{defIdx};
                groupName = sprintf('Unused_start_%s', difficultyLevels{lev});

                % Создаём группу
                mixedGroups{end+1} = groupName;
                groupBuildings{end+1} = [];
                groupIdx = length(mixedGroups);

                % Здание SmallCity с координатами (0,0) – игра подставит стартовую позицию
                buildingInfo = struct();
                buildingInfo.buildingType = 'SmallCity';
                buildingInfo.buildingName = 'Деревня0';
                buildingInfo.defenders = defenders;

                pointCounter = pointCounter + 1;
                points = [points; MAP_CENTER, MAP_CENTER, 1];
                buildingData{pointCounter} = buildingInfo;
                pointToGroup(pointCounter) = 0;
                pointHandles = [pointHandles; plot(ax, MAP_CENTER, MAP_CENTER, 'o', 'Visible', 'off')];
                textHandles = [textHandles; text(ax, MAP_CENTER, MAP_CENTER, '', 'Visible', 'off')];

                groupBuildings{groupIdx} = pointCounter;

                % Placement Rule (если ещё не существует)
                ruleName = sprintf('Unused_starts_%s', difficultyLevels{lev});
                if ~any(strcmp(ruleName, cellfun(@(x) x.name, placementRules, 'UniformOutput', false)))
                    rule.name = ruleName;
                    rule.type = '4';
                    rule.chance = '100';
                    rule.mixedGroups = {groupName, '1'};
                    rule.dependant = {['Diff_' difficultyLevels{lev}]};
                    excl = {'Diff_Easy', 'Diff_Medium', 'Diff_Hard'};
                    excl(strcmpi(excl, ['Diff_' difficultyLevels{lev}])) = [];
                    rule.exclusive = excl;
                    placementRules{end+1} = rule;
                end
            end
        end

        set(groupListBox, 'String', mixedGroups);
        updateGroupBuildingsList();
        updateInfoText();
    end

    function updateMapSize(newSize)
        if isnan(newSize) || newSize < 20 || newSize > 128
            set(mapSizeEdit, 'String', num2str(mapSize));  % возвращаем старое значение
            set(statusBar, 'String', 'Размер карты должен быть от 20 до 128.');
            return;
        end
        newSize = round(newSize);
        mapSize = newSize;
        set(mapSizeEdit, 'String', num2str(mapSize));
        
        % Обновить оси
        set(ax, 'XLim', [0, mapSize], 'YLim', [0, mapSize]);
        set(ax, 'XTick', 0:16:mapSize, 'YTick', 0:16:mapSize);
        
        % Обновить линии симметрии
        half = mapSize/2;
        set(symLineX, 'XData', [half, half], 'YData', [0, mapSize]);
        set(symLineY, 'XData', [0, mapSize], 'YData', [half, half]);
        set(symLineDiag1, 'XData', [0, mapSize], 'YData', [0, mapSize]);
        set(symLineDiag2, 'XData', [0, mapSize], 'YData', [mapSize, 0]);

        % Обновить вписанный круг
        theta = linspace(0, 2*pi, 200);
        set(mapCircle, 'XData', mapSize/2 + (mapSize/2)*cos(theta), ...
                       'YData', mapSize/2 + (mapSize/2)*sin(theta));
        
        % Очистить все точки, так как старые координаты могут выйти за границы
        clearAll();
    end

    function updateCustomDefender()
        customDefenderName = strtrim(get(customDefenderEdit, 'String'));
        if isempty(customDefenderName)
            set(statusBar, 'String', 'Выбран тип из списка');
        else
            set(statusBar, 'String', sprintf('Свой тип защитника: %s', customDefenderName));
        end
    end

    function addCustomBuildingType()
        name = strtrim(get(customBuildingEdit, 'String'));
        if isempty(name)
            set(statusBar, 'String', 'Введите имя кастомного типа здания');
            return;
        end
        % Проверяем, нет ли уже такого в списке
        allTypes = [buildingTypes(:,1); customBuildingTypes(:)];
        if any(strcmp(allTypes, name))
            set(statusBar, 'String', 'Такой тип уже существует');
            return;
        end
        customBuildingTypes{end+1} = name;
        set(customBuildingEdit, 'String', '');
        % Обновляем список (показываем существующие + кастомные)
        updateBuildingTypeList();
        set(statusBar, 'String', sprintf('Добавлен кастомный тип: %s', name));
    end

    function updateBuildingTypeList()
        % Объединяем встроенные и кастомные типы для отображения в listbox
        combined = [buildingTypes(:,1); customBuildingTypes(:)];
        set(buildingTypeListBox, 'String', combined);
    end

    function renumberCityLabels()
        % Обновляет текст меток на карте для всех городов, чтобы они шли по порядку C1, C2, ...
        for i = 1:cityCounter
            if ~isempty(cityTextHandles{i})
                for t = cityTextHandles{i}'
                    if ishandle(t)
                        set(t, 'String', sprintf('C%d', i));
                    end
                end
            end
        end
    end

    function toggleStepSymmetry()
        stepSymmetryEnabled = get(stepSymCheck, 'Value');
        updateSymmetryStatus();
    end

    function xml = generatePlacementRulesXML()
        newline = char(10);
        % Инициализируем строку xml, используя правильную конкатенацию
        xml = ['    <OFF_LIMITS/>', newline];
        
        % Обязательные правила реликвий
        xml = [xml, ...
               '    <PLACEMENT_RULE name="Goody Boxes 100x6" type="1" number="6" chance="100" spacing="7" group_spacing="0" pattern="0" players_keep_away="7" players_stay_near="0" center_keep_away="0" center_stay_near="0" edge_keep_away="0" edge_stay_near="0" tribute_index="-1" tribute_string="Not Set" defenders_min="0" defenders_max="0" defender_spawn_rate_override="-1" defender_type="Default" village_type="Default" difficulty_flags="15">', newline, ...
               '      <MIXED_GROUPS/>', newline, ...
               '      <DEPENDANT_ENTRIES/>', newline, ...
               '      <EXCLUSIVE_ENTRIES/>', newline, ...
               '    </PLACEMENT_RULE>', newline];
        xml = [xml, ...
               '    <PLACEMENT_RULE name="Goody Boxes 70x1" type="1" number="1" chance="70" spacing="7" group_spacing="0" pattern="0" players_keep_away="7" players_stay_near="0" center_keep_away="0" center_stay_near="0" edge_keep_away="0" edge_stay_near="0" tribute_index="-1" tribute_string="Not Set" defenders_min="0" defenders_max="0" defender_spawn_rate_override="-1" defender_type="Default" village_type="Default" difficulty_flags="15">', newline, ...
               '      <MIXED_GROUPS/>', newline, ...
               '      <DEPENDANT_ENTRIES/>', newline, ...
               '      <EXCLUSIVE_ENTRIES/>', newline, ...
               '    </PLACEMENT_RULE>', newline];
        xml = [xml, ...
               '    <PLACEMENT_RULE name="Goody Boxes 30x1" type="1" number="1" chance="30" spacing="7" group_spacing="0" pattern="0" players_keep_away="7" players_stay_near="0" center_keep_away="0" center_stay_near="0" edge_keep_away="0" edge_stay_near="0" tribute_index="-1" tribute_string="Not Set" defenders_min="0" defenders_max="0" defender_spawn_rate_override="-1" defender_type="Default" village_type="Default" difficulty_flags="15">', newline, ...
               '      <MIXED_GROUPS/>', newline, ...
               '      <DEPENDANT_ENTRIES/>', newline, ...
               '      <EXCLUSIVE_ENTRIES/>', newline, ...
               '    </PLACEMENT_RULE>', newline];
        
        % Пользовательские правила
        if ~isempty(placementRules)
            for r = 1:length(placementRules)
                rule = placementRules{r};
                xml = [xml, ...
                       '    <PLACEMENT_RULE name="', rule.name, '" type="', rule.type, '" number="0" chance="', rule.chance, '" spacing="0" group_spacing="0" pattern="1" players_keep_away="0" players_stay_near="0" center_keep_away="0" center_stay_near="0" edge_keep_away="0" edge_stay_near="0" tribute_index="-1" tribute_string="Not Set" defenders_min="0" defenders_max="0" defender_spawn_rate_override="-1" defender_type="Default" village_type="Default" difficulty_flags="15">', newline];
                
                xml = [xml, '      <MIXED_GROUPS>', newline];
                if ~isempty(rule.mixedGroups)
                    for mg = 1:size(rule.mixedGroups, 1)
                        xml = [xml, '        <MIXED_GROUP name="', rule.mixedGroups{mg,1}, '" multiplier="', rule.mixedGroups{mg,2}, '"/>', newline];
                    end
                end
                xml = [xml, '      </MIXED_GROUPS>', newline];
                
                xml = [xml, '      <DEPENDANT_ENTRIES>', newline];
                if ~isempty(rule.dependant)
                    for dep = 1:length(rule.dependant)
                        xml = [xml, '        <MIXED_GROUP name="', rule.dependant{dep}, '"/>', newline];
                    end
                end
                xml = [xml, '      </DEPENDANT_ENTRIES>', newline];
                
                xml = [xml, '      <EXCLUSIVE_ENTRIES>', newline];
                if ~isempty(rule.exclusive)
                    for exc = 1:length(rule.exclusive)
                        xml = [xml, '        <MIXED_GROUP name="', rule.exclusive{exc}, '"/>', newline];
                    end
                end
                xml = [xml, '      </EXCLUSIVE_ENTRIES>', newline];
                
                xml = [xml, '    </PLACEMENT_RULE>', newline];
            end
        end
    end

    function xml = generateStartsXML()
        newline = char(10);
        xml = '';
        if ~isempty(startPoints)
            for i = 1:size(startPoints, 1)
                x = startPoints(i, 1);
                y = startPoints(i, 2);
                g = startPoints(i, 3);
                xml = [xml, '      <START x="', num2str(x), '" y="', num2str(y), '" setup_name="default" group="', num2str(g), '"/>' newline];
            end
        end
    end

    function xml = generateMixedGroupsXML()
        % Возвращает только блоки CASTMEMBER (Mixed Groups), без Placement Rules и стартовых точек
        newline = char(10);
        xml = '';
        
        % MIXED GROUPS (здания)
        if ~isempty(points)
            for g = 1:length(mixedGroups)
                groupName = mixedGroups{g};
                buildingIndices = groupBuildings{g};
                if isempty(buildingIndices), continue; end
                xml = [xml, '      <CASTMEMBER type="MixedGroup" name="', groupName, '" cx="-1" cy="-1" starting_location_index="-1">', newline];
                for i = 1:length(buildingIndices)
                    idx = buildingIndices(i);
                    if idx > size(points,1), continue; end
                    x = points(idx,1); y = points(idx,2);
                    buildingInfo = buildingData{idx};
                    coordX = x * SCALE_COORD; coordY = y * SCALE_COORD;
                    left = coordX; right = coordX+1; top = coordY; bottom = coordY+1;
                    who = '8'; o = num2str(idx-1);
                    defendersXML = '';
                    for d = 1:length(buildingInfo.defenders)
                        defStr = buildingInfo.defenders{d};
                        parts = strsplit(defStr);
                        if length(parts)>=3
                            count = parts{1}; defType = strjoin(parts(3:end));
                            defendersXML = [defendersXML, '                <DEFENDER defenders_min="', count, '" defenders_max="', count, '" defender_type="', defType, '" defender_spawn_rate_override="-1"/>', newline];
                        end
                    end
                    buildingXML = ['        <LANDSCAPE_ENTRY difficulty_flags="15" type="build" name="', buildingInfo.buildingType, '(', o, ') Neutral(', who, ')">', newline, ...
                                   '          <ROOT disallow_direct_access="1">', newline, ...
                                   '            <HEADER encrypted="1" encrypted_ver="1" version="12" filter_flags="-129"/>', newline, ...
                                   '            <BOUNDS left="', num2str(left), '" top="', num2str(top), '" right="', num2str(right), '" bottom="', num2str(bottom), '"/>', newline, ...
                                   '            <BUILDS>', newline, ...
                                   '              <BUILD type="', buildingInfo.buildingType, '" who="', who, '" o="', o, '" cx="0" cy="0" z="0." z_rot="0." no_weathering="0" damage="0" dont_attack="0" difficulty_flags="15" tribute="0" tribute_rate="0" tribute_as_defender="0" name="', buildingInfo.buildingName, '" grid_filters="0" processed_by_loader="1">', newline, ...
                                   defendersXML, ...
                                   '                <LEADERS>', newline, ...
                                   '                  <LEADER friend_level="50." at_war="0" provoked="0" war_from_start="0"/>', newline, ...
                                   '                  <LEADER friend_level="50." at_war="0" provoked="0" war_from_start="0"/>', newline, ...
                                   '                  <LEADER friend_level="50." at_war="0" provoked="0" war_from_start="0"/>', newline, ...
                                   '                  <LEADER friend_level="50." at_war="0" provoked="0" war_from_start="0"/>', newline, ...
                                   '                  <LEADER friend_level="50." at_war="0" provoked="0" war_from_start="0"/>', newline, ...
                                   '                  <LEADER friend_level="50." at_war="0" provoked="0" war_from_start="0"/>', newline, ...
                                   '                  <LEADER friend_level="50." at_war="0" provoked="0" war_from_start="0"/>', newline, ...
                                   '                  <LEADER friend_level="50." at_war="0" provoked="0" war_from_start="0"/>', newline, ...
                                   '                </LEADERS>', newline, ...
                                   '              </BUILD>', newline, ...
                                   '            </BUILDS>', newline, ...
                                   '          </ROOT>', newline, ...
                                   '        </LANDSCAPE_ENTRY>', newline];
                    xml = [xml, buildingXML];
                end
                xml = [xml, '        <CAST_LANDSCAPES/>', newline, '      </CASTMEMBER>', newline];
            end
        end

        % ПУСТЫЕ ГРУППЫ СЛОЖНОСТИ (Diff_*)
        diffGroupNames = {'Diff_Easy', 'Diff_Medium', 'Diff_Hard'};
        for d = 1:length(diffGroupNames)
            idx = find(strcmp(mixedGroups, diffGroupNames{d}), 1);
            if ~isempty(idx) && isempty(groupBuildings{idx})
                xml = [xml, '      <CASTMEMBER type="MixedGroup" name="', diffGroupNames{d}, '" cx="-1" cy="-1" starting_location_index="-1">', newline, ...
                             '        <CAST_LANDSCAPES/>', newline, '      </CASTMEMBER>', newline];
            end
        end

        % РЕСУРСЫ (TIMONIUM)
        if ~isempty(resourcePoints)
            for g = 1:length(resourceGroups)
                resIndices = resourceGroupData{g};
                if isempty(resIndices), continue; end
                groupName = resourceGroups{g};
                displayName = resourceGroupNames{g};
                xml = [xml, '      <CASTMEMBER type="MixedGroup" name="', groupName, '" cx="-1" cy="-1" starting_location_index="-1">', newline];
                for i = 1:length(resIndices)
                    idx = resIndices(i);
                    if idx > size(resourcePoints,1), continue; end
                    x = resourcePoints(idx,1); y = resourcePoints(idx,2);
                    sizeVal = resourcePoints(idx,3); gatherers = resourcePoints(idx,4);
                    coordX = x * SCALE_COORD; coordY = y * SCALE_COORD;
                    left = coordX; right = coordX+1; top = coordY; bottom = coordY+1;
                    resourceData = getResourceData(sizeVal);
                    resourceXML = ['        <LANDSCAPE_ENTRY difficulty_flags="15" type="timonium" name="', displayName, '">', newline, ...
                                   '          <ROOT disallow_direct_access="1">', newline, ...
                                   '            <HEADER encrypted="1" encrypted_ver="1" version="12" filter_flags="-1025"/>', newline, ...
                                   '            <BOUNDS left="', num2str(left), '" top="', num2str(top), '" right="', num2str(right), '" bottom="', num2str(bottom), '"/>', newline, ...
                                   '            <TIMONIUM_PATCHES>', newline, ...
                                   '              <PATCH name="', displayName, '" num_gatherers="', num2str(gatherers), '" active="0" on_filename="timonium_', sprintf('%02d', sizeVal), '.xml">', newline, ...
                                   '                <ROOT disallow_direct_access="1">', newline, ...
                                   '                  <HEADER encrypted="1" encrypted_ver="1" version="12" filter_flags="1024"/>', newline, ...
                                   '                  <BOUNDS left="', num2str(left), '" top="', num2str(top), '" right="', num2str(left + resourceData.patchWidth), '" bottom="', num2str(top + resourceData.patchHeight), '"/>', newline, ...
                                   '                  <TERRAIN_VERTS binary_data="1">', newline, ...
                                   '                    <CORNER_VERTS num="', num2str(resourceData.cornerNum), '" compressed="1" compressed_buff_size="', num2str(resourceData.cornerBuffSize), '" xmlns:dt="urn:schemas-microsoft-com:datatypes" dt:dt="bin.base64" size="', num2str(resourceData.cornerSize), '">', resourceData.cornerVerts, '</CORNER_VERTS>', newline, ...
                                   '                    <CENTER_VERT_COLORS compressed="1" compressed_buff_size="', num2str(resourceData.centerBuffSize), '" xmlns:dt="urn:schemas-microsoft-com:datatypes" dt:dt="bin.base64" size="', num2str(resourceData.centerSize), '" num="', num2str(resourceData.centerNum), '">', resourceData.centerVerts, '</CENTER_VERT_COLORS>', newline, ...
                                   '                  </TERRAIN_VERTS>', newline, ...
                                   '                  <TERRAIN_BASETYPES saved_with_mapindices="1" binary_data="1" compressed="1" compressed_buff_size="', num2str(resourceData.baseBuffSize), '" xmlns:dt="urn:schemas-microsoft-com:datatypes" dt:dt="bin.base64" size="', num2str(resourceData.baseSize), '" num="', num2str(resourceData.baseNum), '">', resourceData.baseTypes, '</TERRAIN_BASETYPES>', newline, ...
                                   '                  <TERRAIN_CODES binary_data="1">', newline, ...
                                   '                    <TCOORD_CODES compressed="1" compressed_buff_size="', num2str(resourceData.tcoordBuffSize), '" xmlns:dt="urn:schemas-microsoft-com:datatypes" dt:dt="bin.base64" size="', num2str(resourceData.tcoordSize), '" num="', num2str(resourceData.tcoordNum), '">', resourceData.tcoordCodes, '</TCOORD_CODES>', newline, ...
                                   '                    <WCOORD_CODES compressed="1" compressed_buff_size="', num2str(resourceData.wcoordBuffSize), '" xmlns:dt="urn:schemas-microsoft-com:datatypes" dt:dt="bin.base64" size="', num2str(resourceData.wcoordSize), '" num="', num2str(resourceData.wcoordNum), '">', resourceData.wcoordCodes, '</WCOORD_CODES>', newline, ...
                                   '                  </TERRAIN_CODES>', newline, ...
                                   '                  <TERRAIN_PREFABS binary_data="1">', newline, ...
                                   '                    <FILENAMES/>', newline, ...
                                   '                    <CASTNAMES/>', newline, ...
                                   '                    <PREFAB_INFO num="0"/>', newline, ...
                                   '                  </TERRAIN_PREFABS>', newline, ...
                                   '                  <TREES version="1"/>', newline, ...
                                   '                  <GRASS/>', newline, ...
                                   '                  <UNITS/>', newline, ...
                                   '                  <BUILDS/>', newline, ...
                                   '                  <ITEMS/>', newline, ...
                                   '                </ROOT>', newline, ...
                                   '              </PATCH>', newline, ...
                                   '            </TIMONIUM_PATCHES>', newline, ...
                                   '          </ROOT>', newline, ...
                                   '        </LANDSCAPE_ENTRY>', newline];
                    xml = [xml, resourceXML];
                end
                xml = [xml, '        <CAST_LANDSCAPES/>', newline, '      </CASTMEMBER>', newline];
            end
        end
    end

    function mode = chooseRuleSaveMode()
        dlg = dialog('Name', 'Режим сохранения правил', ...
                     'Position', [500, 400, 280, 150], ...
                     'WindowStyle', 'modal');
        uicontrol('Parent', dlg, 'Style', 'text', ...
                  'String', 'Как сохранить Placement Rules?', ...
                  'FontSize', 10, 'FontWeight', 'bold', ...
                  'Position', [20, 100, 240, 25]);
        uicontrol('Parent', dlg, 'Style', 'pushbutton', ...
                  'String', 'Заменить все правила', ...
                  'Position', [30, 50, 100, 35], ...
                  'Callback', @(src,~) closeDialog('replace'));
        uicontrol('Parent', dlg, 'Style', 'pushbutton', ...
                  'String', 'Дополнить правила', ...
                  'Position', [150, 50, 100, 35], ...
                  'Callback', @(src,~) closeDialog('append'));
        
        % Ждём закрытия
        mode = 'cancel';  % значение по умолчанию
        uiwait(dlg);
        
        function closeDialog(choice)
            mode = choice;
            delete(dlg);
        end
    end

    function saveProject()
    [filename, pathname] = uiputfile('*.prj', 'Сохранить проект как');
    if isequal(filename, 0)
        set(statusBar, 'String', 'Сохранение проекта отменено');
        return;
    end
    fullpath = fullfile(pathname, filename);
    
    projectData = struct();
    
    % --- Основные данные ---
    projectData.mapSize = mapSize;
    projectData.points = points;
    projectData.buildingData = buildingData;
    projectData.pointCounter = pointCounter;
    projectData.currentColor = currentColor;
    projectData.currentBuildingType = currentBuildingType;
    projectData.currentBuildingName = currentBuildingName;
    projectData.currentDefenderType = currentDefenderType;
    projectData.currentDefenderCount = currentDefenderCount;
    projectData.defenderList = defenderList;
    projectData.customDefenderName = customDefenderName;
    projectData.customBuildingType = customBuildingType;
    
    % Группы
    projectData.mixedGroups = mixedGroups;
    projectData.groupBuildings = groupBuildings;
    projectData.currentGroupIndex = currentGroupIndex;
    
    % Симметрия
    projectData.symXEnabled = symXEnabled;
    projectData.symYEnabled = symYEnabled;
    projectData.symDiag1Enabled = symDiag1Enabled;
    projectData.symDiag2Enabled = symDiag2Enabled;
    projectData.stepSymmetryEnabled = stepSymmetryEnabled;
    projectData.rotationSymmetryEnabled = rotationSymmetryEnabled;
    projectData.playerCount = playerCount;
    
    % Ресурсы (залежи)
    projectData.resourcePoints = resourcePoints;
    projectData.resourceGroups = resourceGroups;
    projectData.resourceGroupData = resourceGroupData;
    projectData.resourceGroupNames = resourceGroupNames;
    projectData.resourceCurrentGroupIndex = resourceCurrentGroupIndex;
    projectData.resourceSize = resourceSize;
    projectData.resourceGatherers = resourceGatherers;
    projectData.resourceName = resourceName;
    projectData.resourceCounter = resourceCounter;
    projectData.resourceHandles = [];   % не сохраняем handles
    projectData.resourceTextHandles = [];
    
    % Стартовые точки (важно!)
    projectData.startPoints = startPoints;
    projectData.startCounter = startCounter;
    projectData.startGroup = startGroup;
    projectData.selectedStartPoint = selectedStartPoint;
    projectData.startPointHandles = [];
    projectData.startTextHandles = [];
    
    % Правила размещения
    projectData.placementRules = placementRules;
    
    % Города
    projectData.cityPoints = cityPoints;
    projectData.cityDefenders = cityDefenders;
    projectData.cityCounter = cityCounter;
    projectData.selectedCity = selectedCity;
    projectData.cityHandles = [];
    projectData.cityTextHandles = [];
    
    % Слоты малых зданий
    projectData.buildingSlots = buildingSlots;
    projectData.buildingSlotDefenders = buildingSlotDefenders;
    projectData.buildingSlotCounter = buildingSlotCounter;
    projectData.selectedBuildingSlot = selectedBuildingSlot;
    projectData.availableBuildingTypes = availableBuildingTypes;
    projectData.customBuildingTypes = customBuildingTypes;
    projectData.buildingSlotHandles = [];
    projectData.buildingSlotTextHandles = [];
    
    % Ресурсные слоты
    projectData.resourceSlotPoints = resourceSlotPoints;
    projectData.resourceSlotSizes = resourceSlotSizes;
    projectData.resourceSlotCounter = resourceSlotCounter;
    projectData.selectedResourceSlot = selectedResourceSlot;
    projectData.resourceSlotHandles = [];
    projectData.resourceSlotTextHandles = [];
    
    % Сложность и варианты
    projectData.difficultyDefenders = difficultyDefenders;
    projectData.selectedDifficulty = selectedDifficulty;
    projectData.unusedStartDefenders = unusedStartDefenders;
    
    % Дополнительные
    projectData.lastAddedPoints = lastAddedPoints;
    projectData.moveTarget = moveTarget;
    projectData.selectedBuilding = selectedBuilding;
    projectData.pointHandles = [];
    projectData.textHandles = [];
    
    try
        save(fullpath, 'projectData', '-v7');
        set(statusBar, 'String', sprintf('Проект сохранён в %s', filename));
    catch ME
        set(statusBar, 'String', ['Ошибка сохранения: ' ME.message]);
    end
end

    function loadProject()
    [filename, pathname] = uigetfile('*.prj', 'Загрузить проект');
    if isequal(filename, 0)
        set(statusBar, 'String', 'Загрузка проекта отменена');
        return;
    end
    fullpath = fullfile(pathname, filename);
    
    try
        data = load(fullpath);
        if ~isfield(data, 'projectData')
            set(statusBar, 'String', 'Неверный формат файла проекта');
            return;
        end
        projectData = data.projectData;
    catch ME
        set(statusBar, 'String', ['Ошибка загрузки: ' ME.message]);
        return;
    end
    
    % --- Очищаем текущие данные (но сохраняем GUI-элементы) ---
    clearAll();  % очищает точки, ресурсы и т.д.
    
    % --- Восстанавливаем переменные с проверкой наличия полей ---
    mapSize = projectData.mapSize;
    points = projectData.points;
    buildingData = projectData.buildingData;
    pointCounter = projectData.pointCounter;
    currentColor = projectData.currentColor;
    currentBuildingType = projectData.currentBuildingType;
    currentBuildingName = projectData.currentBuildingName;
    currentDefenderType = projectData.currentDefenderType;
    currentDefenderCount = projectData.currentDefenderCount;
    defenderList = projectData.defenderList;
    customDefenderName = projectData.customDefenderName;
    customBuildingType = projectData.customBuildingType;
    
    mixedGroups = projectData.mixedGroups;
    groupBuildings = projectData.groupBuildings;
    currentGroupIndex = projectData.currentGroupIndex;
    
    symXEnabled = projectData.symXEnabled;
    symYEnabled = projectData.symYEnabled;
    symDiag1Enabled = projectData.symDiag1Enabled;
    symDiag2Enabled = projectData.symDiag2Enabled;
    stepSymmetryEnabled = projectData.stepSymmetryEnabled;
    rotationSymmetryEnabled = projectData.rotationSymmetryEnabled;
    playerCount = projectData.playerCount;
    
    resourcePoints = projectData.resourcePoints;
    resourceGroups = projectData.resourceGroups;
    resourceGroupData = projectData.resourceGroupData;
    resourceGroupNames = projectData.resourceGroupNames;
    resourceCurrentGroupIndex = projectData.resourceCurrentGroupIndex;
    resourceSize = projectData.resourceSize;
    resourceGatherers = projectData.resourceGatherers;
    resourceName = projectData.resourceName;
    resourceCounter = projectData.resourceCounter;
    
    % --- ВАЖНО: startPoints должна быть матрицей с 3 столбцами ---
    startPoints = projectData.startPoints;
    if size(startPoints, 2) ~= 3 && ~isempty(startPoints)
        % Если вдруг загрузилось неправильно, преобразуем
        if size(startPoints, 2) == 2
            startPoints = [startPoints, zeros(size(startPoints,1), 1)];
        elseif size(startPoints, 2) == 1
            startPoints = [];
        end
    end
    startCounter = projectData.startCounter;
    startGroup = projectData.startGroup;
    selectedStartPoint = projectData.selectedStartPoint;
    
    placementRules = projectData.placementRules;
    
    cityPoints = projectData.cityPoints;
    cityDefenders = projectData.cityDefenders;
    cityCounter = projectData.cityCounter;
    selectedCity = projectData.selectedCity;
    
    buildingSlots = projectData.buildingSlots;
    buildingSlotDefenders = projectData.buildingSlotDefenders;
    buildingSlotCounter = projectData.buildingSlotCounter;
    selectedBuildingSlot = projectData.selectedBuildingSlot;
    availableBuildingTypes = projectData.availableBuildingTypes;
    customBuildingTypes = projectData.customBuildingTypes;
    
    resourceSlotPoints = projectData.resourceSlotPoints;
    resourceSlotSizes = projectData.resourceSlotSizes;
    resourceSlotCounter = projectData.resourceSlotCounter;
    selectedResourceSlot = projectData.selectedResourceSlot;
    
    difficultyDefenders = projectData.difficultyDefenders;
    selectedDifficulty = projectData.selectedDifficulty;
    unusedStartDefenders = projectData.unusedStartDefenders;
    
    if isfield(projectData, 'lastAddedPoints')
        lastAddedPoints = projectData.lastAddedPoints;
    else
        lastAddedPoints = [];
    end
    if isfield(projectData, 'moveTarget')
        moveTarget = projectData.moveTarget;
    else
        moveTarget = 0;
    end
    if isfield(projectData, 'selectedBuilding')
        selectedBuilding = projectData.selectedBuilding;
    else
        selectedBuilding = 0;
    end
    
    % --- Обнуляем все handles (они будут пересозданы) ---
    pointHandles = [];
    textHandles = [];
    resourceHandles = [];
    resourceTextHandles = [];
    startPointHandles = [];
    startTextHandles = [];
    cityHandles = cell(1, max(1, cityCounter));
    cityTextHandles = cell(1, max(1, cityCounter));
    buildingSlotHandles = cell(1, max(1, buildingSlotCounter));
    buildingSlotTextHandles = cell(1, max(1, buildingSlotCounter));
    resourceSlotHandles = cell(1, max(1, resourceSlotCounter));
    resourceSlotTextHandles = cell(1, max(1, resourceSlotCounter));
    
    % --- Обновляем интерфейс (оси, чекбоксы, списки) ---
    set(ax, 'XLim', [0, mapSize], 'YLim', [0, mapSize]);
    set(ax, 'XTick', 0:16:mapSize, 'YTick', 0:16:mapSize);
    half = mapSize/2;
    set(symLineX, 'XData', [half, half], 'YData', [0, mapSize]);
    set(symLineY, 'XData', [0, mapSize], 'YData', [half, half]);
    set(symLineDiag1, 'XData', [0, mapSize], 'YData', [0, mapSize]);
    set(symLineDiag2, 'XData', [0, mapSize], 'YData', [mapSize, 0]);
    theta = linspace(0, 2*pi, 200);
    set(mapCircle, 'XData', mapSize/2 + (mapSize/2)*cos(theta), ...
                   'YData', mapSize/2 + (mapSize/2)*sin(theta));
    
    set(symXCheck, 'Value', symXEnabled);
    set(symYCheck, 'Value', symYEnabled);
    set(symDiag1Check, 'Value', symDiag1Enabled);
    set(symDiag2Check, 'Value', symDiag2Enabled);
    set(stepSymCheck, 'Value', stepSymmetryEnabled);
    set(rotSymCheck, 'Value', rotationSymmetryEnabled);
    set(playerCountPopup, 'Value', find(strcmp(get(playerCountPopup, 'String'), num2str(playerCount))));
    updateSymmetryStatus();
    
    for i = 1:8
        if i == currentColor
            set(colorButtons(i), 'BackgroundColor', colors(i,:) * 0.7);
        else
            set(colorButtons(i), 'BackgroundColor', colors(i,:));
        end
    end
    
    set(buildingPopup, 'Value', currentBuildingType);
    set(buildingNameEdit, 'String', currentBuildingName);
    set(defenderPopup, 'Value', currentDefenderType);
    set(defenderCountEdit, 'String', num2str(currentDefenderCount));
    set(defenderListBox, 'String', defenderList);
    set(customDefenderEdit, 'String', customDefenderName);
    set(customTypeEdit, 'String', customBuildingType);
    
    set(groupListBox, 'String', mixedGroups);
    set(groupListBox, 'Value', currentGroupIndex);
    updateGroupInfo();
    updateGroupBuildingsList();
    
    set(resourceGroupListBox, 'String', resourceGroups);
    set(resourceGroupListBox, 'Value', resourceCurrentGroupIndex);
    set(resourceSizePopup, 'Value', find([3,4,5,6,7,8,9,10,11,12] == resourceSize));
    set(resourceNameEdit, 'String', resourceName);
    updateResourceGroupDisplay();
    updateResourceList();
    
    updateStartPointsList();
    updateCityList();
    updateBuildingSlotList();
    updateResSlotList();
    
    for lev = 1:3
        refreshVariantList(lev);
    end
    updateUnusedPopups();
    updateUnusedStatus();
    
    % --- Перерисовываем точки (здания) ---
    for i = 1:size(points, 1)
        x = points(i,1);
        y = points(i,2);
        colorIdx = points(i,3);
        h = plot(ax, x, y, 'o', ...
                 'MarkerSize', 12, ...
                 'MarkerFaceColor', colors(colorIdx, :), ...
                 'MarkerEdgeColor', 'k', ...
                 'LineWidth', 1.5, ...
                 'Tag', sprintf('point_%d', i));
        pointHandles = [pointHandles; h];
        t = text(ax, x + 2, y + 2, sprintf('%d', i), ...
                 'FontSize', 9, ...
                 'FontWeight', 'bold', ...
                 'Color', 'black', ...
                 'Tag', sprintf('text_%d', i));
        textHandles = [textHandles; t];
    end
    
    % --- Перерисовываем ресурсы (залежи) ---
    for i = 1:size(resourcePoints, 1)
        x = resourcePoints(i,1);
        y = resourcePoints(i,2);
        sizeVal = resourcePoints(i,3);
        h = plot(ax, x, y, 'd', ...
                 'MarkerSize', 14, ...
                 'MarkerFaceColor', [1, 0.8, 0], ...
                 'MarkerEdgeColor', 'k', ...
                 'LineWidth', 2, ...
                 'Tag', sprintf('resource_%d', i));
        resourceHandles = [resourceHandles; h];
        t = text(ax, x + 3, y + 3, sprintf('R%d [%d]', i, sizeVal), ...
                 'FontSize', 7, ...
                 'FontWeight', 'bold', ...
                 'Color', [0.6, 0.4, 0], ...
                 'Tag', sprintf('resource_text_%d', i));
        resourceTextHandles = [resourceTextHandles; t];
    end
    
    % --- Перерисовываем стартовые точки ---
    for i = 1:size(startPoints, 1)
        x = startPoints(i,1);
        y = startPoints(i,2);
        g = startPoints(i,3);
        h = plot(ax, x, y, '^', ...
                 'MarkerSize', 14, ...
                 'MarkerFaceColor', [0, 0.8, 0], ...
                 'MarkerEdgeColor', 'k', ...
                 'LineWidth', 2, ...
                 'Tag', sprintf('start_%d', i));
        startPointHandles = [startPointHandles; h];
        t = text(ax, x + 3, y + 3, sprintf('S%d G%d', i, g), ...
                 'FontSize', 8, ...
                 'FontWeight', 'bold', ...
                 'Color', [0, 0.6, 0], ...
                 'Tag', sprintf('start_text_%d', i));
        startTextHandles = [startTextHandles; t];
    end
    
    % --- Перерисовываем города ---
    for i = 1:cityCounter
        pts = cityPoints{i};
        cityHandles{i} = [];
        cityTextHandles{i} = [];
        for p = 1:size(pts, 1)
            h = plot(ax, pts(p,1), pts(p,2), 's', ...
                     'MarkerSize', 14, ...
                     'MarkerFaceColor', [0.8, 0.8, 1], ...
                     'MarkerEdgeColor', 'k', ...
                     'LineWidth', 2, ...
                     'Tag', sprintf('city_%d', i));
            cityHandles{i} = [cityHandles{i}; h];
            t = text(ax, pts(p,1)+3, pts(p,2)+3, sprintf('C%d', i), ...
                     'FontSize', 8, ...
                     'FontWeight', 'bold', ...
                     'Color', [0, 0, 0.6], ...
                     'Tag', sprintf('city_text_%d', i));
            cityTextHandles{i} = [cityTextHandles{i}; t];
        end
    end
    
    % --- Перерисовываем слоты малых зданий ---
    for i = 1:buildingSlotCounter
        pts = buildingSlots{i};
        buildingSlotHandles{i} = [];
        buildingSlotTextHandles{i} = [];
        for p = 1:size(pts, 1)
            h = plot(ax, pts(p,1), pts(p,2), '^', ...
                     'MarkerSize', 10, ...
                     'MarkerFaceColor', [1, 0.7, 0.7], ...
                     'MarkerEdgeColor', 'k', ...
                     'LineWidth', 1.5, ...
                     'Tag', sprintf('bldslot_%d', i));
            buildingSlotHandles{i} = [buildingSlotHandles{i}; h];
            t = text(ax, pts(p,1)+3, pts(p,2)+3, sprintf('B%d', i), ...
                     'FontSize', 8, ...
                     'FontWeight', 'bold', ...
                     'Color', [0.8, 0, 0], ...
                     'Tag', sprintf('bldslot_text_%d', i));
            buildingSlotTextHandles{i} = [buildingSlotTextHandles{i}; t];
        end
    end
    
    % --- Перерисовываем ресурсные слоты ---
    for i = 1:resourceSlotCounter
        pts = resourceSlotPoints{i};
        resourceSlotHandles{i} = [];
        resourceSlotTextHandles{i} = [];
        for p = 1:size(pts, 1)
            h = plot(ax, pts(p,1), pts(p,2), 'd', ...
                     'MarkerSize', 12, ...
                     'MarkerFaceColor', [0.9, 0.9, 0.4], ...
                     'MarkerEdgeColor', 'k', ...
                     'LineWidth', 2, ...
                     'Tag', sprintf('resslot_%d', i));
            resourceSlotHandles{i} = [resourceSlotHandles{i}; h];
            t = text(ax, pts(p,1)+3, pts(p,2)+3, sprintf('RS%d', i), ...
                     'FontSize', 8, ...
                     'FontWeight', 'bold', ...
                     'Color', [0.6, 0.6, 0], ...
                     'Tag', sprintf('resslot_text_%d', i));
            resourceSlotTextHandles{i} = [resourceSlotTextHandles{i}; t];
        end
    end
    
    % --- Обновляем все списки и статус ---
    updateAllBuildingsList();
    updateStartPointsList();
    updateCityList();
    updateBuildingSlotList();
    updateResSlotList();
    updateInfoText();
    updateResourceList();
    
    set(statusBar, 'String', sprintf('Проект загружен: %s', filename));
end
end