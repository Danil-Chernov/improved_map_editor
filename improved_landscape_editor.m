function terrain_editor_gui()
    % TERRAIN_EDITOR_GUI  Редактор ландшафта на основе слоёв (оптимизирован, масштабируемый)
    %   - Масштабирование всех размеров к игровым клеткам.
    %   - Быстрая и корректная запись TGA.
    %   - Симметрия кисти с отображением осей.
    %   - Слои, стили, дюны Пуассона, проходы, извилистые границы.
    %   - Количество дюн пропорционально площади карты (для карты 64: пустыня 60, гребни 30).
    %   - Первый слой называется "Слой 1".
    %   - Глобальный базовый ландшафт с амплитудой 0.1 и галочкой.
    %   - Стиль "Суперплоскость" – абсолютно ровная поверхность, но глобальный ландшафт действует.

    MINIMAP_SIZE  = 256;
    MAP_SIZES     = [16,32,48,64,80,96,112,128];
    BASE_MAP_SIZE = 64;
    MAX_HEIGHT    = 8000;
    BRUSH_RADIUS  = 8;

    styles = {...
        'Горы',                  'mountain',     [0.7 0.5 0.1];
        'Холмы',                 'hill',         [0.9 0.8 0.3];
        'Равнина',               'plain',        [0.5 0.8 0.3];
        'Низина',                'basin',        [0.2 0.2 0.6];
        'Вулканическая равнина', 'volcanic',     [0.3 0.3 0.3];
        'Пустыня',               'desert',       [0.9 0.8 0.4];
        'Пустынные гребни',      'desert_ridge', [0.8 0.6 0.2];
        'Суперплоскость',        'superflat',    [0.8 0.8 0.8];
        };
    styleNames   = styles(:,1);
    styleIds     = styles(:,2);
    styleColors  = cat(1, styles{:,3});

    layers = struct('mask', {}, 'height', {}, 'style', {}, 'name', {}, 'color', {}, ...
                    'autoSigma', {}, 'sigma', {}, 'ridgeAngle', {});
    defaultLayer = struct(...
        'mask', false(MINIMAP_SIZE, MINIMAP_SIZE), ...
        'height', 0.5, ...
        'style', 'plain', ...
        'name', 'Слой 1', ...
        'color', styleColors(3,:), ...
        'autoSigma', true, ...
        'sigma', 1, ...
        'ridgeAngle', 0);
    layers(end+1) = defaultLayer;
    currentLayer = 1;

    passMask = false(MINIMAP_SIZE, MINIMAP_SIZE);
    drawMode = 'layer';
    paintMode = 'paint';
    symmetryX = false;
    symmetryY = false;

    [brushX, brushY] = meshgrid(single(1:MINIMAP_SIZE), single(1:MINIMAP_SIZE));

    fig = figure('Name','Редактор ландшафта (слои)','NumberTitle','off',...
                 'Position',[50,40,1100,740],...
                 'MenuBar','none','ToolBar','none',...
                 'CloseRequestFcn',@closeFig);

    toolPanel = uipanel('Parent',fig,'Units','pixels',...
                        'Position',[640,30,440,670],...
                        'Title','Инструменты','FontSize',10);

    ax = axes('Parent',fig,'Units','pixels','Position',[30,40,580,580]);
    imH = image(ax, zeros(MINIMAP_SIZE, MINIMAP_SIZE, 3));
    axis(ax,'equal','tight'); title(ax,'Мини‑карта');
    set(ax,'XTick',[],'YTick',[]);

    theta = linspace(0,2*pi,200);
    CENTER = MINIMAP_SIZE/2;
    hold(ax,'on');
    circleH = plot(ax, CENTER + CENTER*cos(theta), CENTER + CENTER*sin(theta), ...
                   'Color',[1 1 1 0.6],'LineWidth',1.5,'LineStyle','--');

    symXLine = plot(ax, [CENTER, CENTER], [1, MINIMAP_SIZE], ...
                    'Color', [1 0.5 0 0.7], 'LineWidth', 1.5, 'LineStyle', ':', ...
                    'Visible', 'off');
    symYLine = plot(ax, [1, MINIMAP_SIZE], [CENTER, CENTER], ...
                    'Color', [1 0.5 0 0.7], 'LineWidth', 1.5, 'LineStyle', ':', ...
                    'Visible', 'off');

    % ---------- элементы управления ----------
    yPos = 640;

    mapSizePopup = uicontrol('Parent',toolPanel,'Style','popupmenu',...
        'String',cellstr(num2str(MAP_SIZES')),...
        'Value',4,...
        'Position',[10, yPos-20, 80, 22],...
        'Callback',@(~,~) updateCircle());
    updateCircle();

    uicontrol('Parent',toolPanel,'Style','text',...
        'String','Слои:','FontSize',10,'FontWeight','bold',...
        'Position',[10, yPos-50, 100,20]);
    layerListbox = uicontrol('Parent',toolPanel,'Style','listbox',...
        'String',{layers.name},'Value',1,...
        'Position',[10, yPos-250, 180, 190],...
        'Callback',@onSelectLayer);
    uicontrol('Parent',toolPanel,'Style','pushbutton',...
        'String','Добавить','Position',[10, yPos-275, 60,25],...
        'Callback',@addLayer);
    uicontrol('Parent',toolPanel,'Style','pushbutton',...
        'String','Удалить','Position',[75, yPos-275, 60,25],...
        'Callback',@deleteLayer);

    uicontrol('Parent',toolPanel,'Style','text',...
        'String','Высота (0-1):','Position',[10, yPos-300, 100,15]);
    heightEdit = uicontrol('Parent',toolPanel,'Style','edit',...
        'String','0.5','Position',[10, yPos-320, 80,25],...
        'Callback',@onHeightChange);

    uicontrol('Parent',toolPanel,'Style','text',...
        'String','Стиль:','Position',[10, yPos-345, 80,15]);
    stylePopup = uicontrol('Parent',toolPanel,'Style','popupmenu',...
        'String',styleNames,'Value',3,...
        'Position',[10, yPos-365, 80,22],...
        'Callback',@onStyleChange);

    uicontrol('Parent',toolPanel,'Style','text',...
        'String','σ слоя:','Position',[10, yPos-390, 80,15]);
    sigmaLayerEdit = uicontrol('Parent',toolPanel,'Style','edit',...
        'String','1',...
        'Position',[10, yPos-410, 60,25],...
        'Callback',@onLayerSigmaChange);
    autoSigmaCheck = uicontrol('Parent',toolPanel,'Style','checkbox',...
        'String','Авто-σ','Value',1,...
        'Position',[80, yPos-410, 80,20],...
        'Callback',@onAutoSigmaToggle);

    uicontrol('Parent',toolPanel,'Style','text',...
        'String','Угол дюн (°):','Position',[10, yPos-435, 100,15],...
        'Tag','ridgeAngleLabel');
    ridgeAngleEdit = uicontrol('Parent',toolPanel,'Style','edit',...
        'String','0',...
        'Position',[10, yPos-455, 60,25],...
        'Callback',@onRidgeAngleChange,...
        'Tag','ridgeAngleEdit');

    uicontrol('Parent',toolPanel,'Style','text',...
        'String','Режим кисти:','FontWeight','bold',...
        'Position',[200, yPos-100, 100,15]);
    modeGroup = uibuttongroup('Parent',toolPanel,'Units','pixels',...
        'Position',[200, yPos-155, 150, 50],...
        'SelectionChangedFcn',@onModeChanged);
    layerRadio = uicontrol(modeGroup,'Style','radiobutton',...
        'String','Слой','Position',[5,25,60,20],'Value',1);
    passRadio  = uicontrol(modeGroup,'Style','radiobutton',...
        'String','Проход','Position',[70,25,70,20]);

    paintToggle = uicontrol('Parent',toolPanel,'Style','togglebutton',...
        'String','Кисть','Value',1,...
        'Position',[200, yPos-180, 70,25],...
        'Callback',@(src,~) setPaintMode(src,'paint'));
    eraseToggle = uicontrol('Parent',toolPanel,'Style','togglebutton',...
        'String','Ластик','Value',0,...
        'Position',[275, yPos-180, 70,25],...
        'Callback',@(src,~) setPaintMode(src,'erase'));

    uicontrol('Parent',toolPanel,'Style','text',...
        'String','Радиус:','Position',[200, yPos-210, 80,15]);
    radiusEdit = uicontrol('Parent',toolPanel,'Style','edit',...
        'String',num2str(BRUSH_RADIUS),...
        'Position',[200, yPos-230, 70,25],...
        'Callback',@(src,~) updateRadius(src));

    uicontrol('Parent',toolPanel,'Style','text',...
        'String','σ базовая:','Position',[200, yPos-260, 100,15]);
    sigmaBaseEdit = uicontrol('Parent',toolPanel,'Style','edit',...
        'String','1',...
        'Position',[200, yPos-280, 70,25]);

    uicontrol('Parent',toolPanel,'Style','text',...
        'String','Сила расширения склонов (k):','Position',[200, yPos-305, 160,15]);
    kSensEdit = uicontrol('Parent',toolPanel,'Style','edit',...
        'String','1.0',...
        'Position',[200, yPos-325, 70,25]);

    uicontrol('Parent',toolPanel,'Style','text',...
        'String','Сила горного перехода:','Position',[200, yPos-350, 130,15]);
    ridgeStrengthEdit = uicontrol('Parent',toolPanel,'Style','edit',...
        'String','1.0',...
        'Position',[200, yPos-370, 70,25]);

    uicontrol('Parent',toolPanel,'Style','text',...
        'String','Max Height (м):','Position',[200, yPos-395, 100,15]);
    maxHeightEdit = uicontrol('Parent',toolPanel,'Style','edit',...
        'String',num2str(MAX_HEIGHT),...
        'Position',[200, yPos-415, 70,25]);

    borderNoiseCheck = uicontrol('Parent',toolPanel,'Style','checkbox',...
        'String','Извилистые границы','Value',1,...
        'Position',[200, yPos-440, 130,20]);

    globalNoiseCheck = uicontrol('Parent',toolPanel,'Style','checkbox',...
        'String','Базовый ландшафт','Value',1,...
        'Position',[200, yPos-465, 130,20]);

    uicontrol('Parent',toolPanel,'Style','pushbutton',...
        'String','Сгенерировать TGA',...
        'Position',[200, yPos-500, 150,30],...
        'BackgroundColor',[0.7,1,0.7],...
        'Callback',@(~,~) generateTGA());
    uicontrol('Parent',toolPanel,'Style','pushbutton',...
        'String','Очистить всё',...
        'Position',[200, yPos-540, 70,30],...
        'BackgroundColor',[1,0.8,0.8],...
        'Callback',@(~,~) clearAll());
    uicontrol('Parent',toolPanel,'Style','pushbutton',...
        'String','Очистить проход',...
        'Position',[280, yPos-540, 100,30],...
        'BackgroundColor',[0.8,0.9,1],...
        'Callback',@(~,~) clearPassMask());

    uicontrol('Parent',toolPanel,'Style','text',...
        'String','Симметрия:','Position',[200, yPos-20, 100,15]);
    symmetryXCheck = uicontrol('Parent',toolPanel,'Style','checkbox',...
        'String','по X','Value',0,...
        'Position',[200, yPos-40, 70,20],...
        'Callback',@onSymmetryXChange);
    symmetryYCheck = uicontrol('Parent',toolPanel,'Style','checkbox',...
        'String','по Y','Value',0,...
        'Position',[280, yPos-40, 70,20],...
        'Callback',@onSymmetryYChange);

    updateMinimapDisplay();
    updateLayerUI();

    set(fig,'WindowButtonDownFcn',@startDraw);
    set(fig,'WindowButtonUpFcn',@stopDraw);
    drawing = false;

    % ========== вложенные функции ==========
    function updateLayerUI()
        set(layerListbox,'String',{layers.name},'Value',currentLayer);
        set(heightEdit,'String',num2str(layers(currentLayer).height));
        styleIdx = find(strcmp(styleIds, layers(currentLayer).style));
        if isempty(styleIdx), styleIdx = 3; end
        set(stylePopup,'Value',styleIdx);
        set(autoSigmaCheck,'Value',layers(currentLayer).autoSigma);
        set(sigmaLayerEdit,'String',num2str(layers(currentLayer).sigma));
        if layers(currentLayer).autoSigma
            set(sigmaLayerEdit,'Enable','off');
        else
            set(sigmaLayerEdit,'Enable','on');
        end
        set(ridgeAngleEdit,'String',num2str(layers(currentLayer).ridgeAngle));
        if any(strcmp(layers(currentLayer).style, {'desert','desert_ridge'}))
            set(findobj('Tag','ridgeAngleLabel'),'Visible','on');
            set(ridgeAngleEdit,'Visible','on');
        else
            set(findobj('Tag','ridgeAngleLabel'),'Visible','off');
            set(ridgeAngleEdit,'Visible','off');
        end
    end

    function onSelectLayer(~,~)
        currentLayer = get(layerListbox,'Value');
        if currentLayer > numel(layers)
            currentLayer = numel(layers);
            set(layerListbox,'Value',currentLayer);
        end
        updateLayerUI();
        updateMinimapDisplay();
    end

    function addLayer(~,~)
        newName = sprintf('Слой %d', numel(layers)+1);
        newLayer = struct(...
            'mask', false(MINIMAP_SIZE, MINIMAP_SIZE), ...
            'height', 0.5, ...
            'style', 'plain', ...
            'name', newName, ...
            'color', styleColors(3,:), ...
            'autoSigma', true, ...
            'sigma', str2double(get(sigmaBaseEdit,'String')), ...
            'ridgeAngle', 0);
        layers(end+1) = newLayer;
        currentLayer = numel(layers);
        updateLayerUI();
        updateMinimapDisplay();
    end

    function deleteLayer(~,~)
        if numel(layers) <= 1
            errordlg('Должен остаться хотя бы один слой.','Ошибка');
            return;
        end
        layers(currentLayer) = [];
        if currentLayer > numel(layers)
            currentLayer = numel(layers);
        end
        updateLayerUI();
        updateMinimapDisplay();
    end

    function onHeightChange(src,~)
        val = str2double(get(src,'String'));
        if ~isnan(val) && val>=0 && val<=1
            layers(currentLayer).height = val;
        else
            set(src,'String',num2str(layers(currentLayer).height));
        end
        updateMinimapDisplay();
    end

    function onStyleChange(src,~)
        idx = get(src,'Value');
        layers(currentLayer).style = styleIds{idx};
        layers(currentLayer).color = styleColors(idx,:);
        if any(strcmp(layers(currentLayer).style, {'desert','desert_ridge'}))
            set(findobj('Tag','ridgeAngleLabel'),'Visible','on');
            set(ridgeAngleEdit,'Visible','on');
        else
            set(findobj('Tag','ridgeAngleLabel'),'Visible','off');
            set(ridgeAngleEdit,'Visible','off');
        end
        updateMinimapDisplay();
    end

    function onAutoSigmaToggle(src,~)
        layers(currentLayer).autoSigma = get(src,'Value');
        if layers(currentLayer).autoSigma
            set(sigmaLayerEdit,'Enable','off');
        else
            set(sigmaLayerEdit,'Enable','on');
        end
    end

    function onLayerSigmaChange(src,~)
        val = str2double(get(src,'String'));
        if ~isnan(val) && val>0
            layers(currentLayer).sigma = val;
        else
            set(src,'String',num2str(layers(currentLayer).sigma));
        end
    end

    function onRidgeAngleChange(src,~)
        val = str2double(get(src,'String'));
        if ~isnan(val)
            layers(currentLayer).ridgeAngle = val;
        else
            set(src,'String',num2str(layers(currentLayer).ridgeAngle));
        end
    end

    function onSymmetryXChange(src,~)
        symmetryX = get(src,'Value');
        set(symXLine, 'Visible', onoff(symmetryX));
    end

    function onSymmetryYChange(src,~)
        symmetryY = get(src,'Value');
        set(symYLine, 'Visible', onoff(symmetryY));
    end

    function s = onoff(val)
        if val, s = 'on'; else, s = 'off'; end
    end

    function onModeChanged(~,event)
        if strcmp(event.NewValue.String,'Слой')
            drawMode = 'layer';
        else
            drawMode = 'pass';
        end
        updateMinimapDisplay();
    end

    function setPaintMode(src, mode)
        paintMode = mode;
        set(paintToggle,'Value',strcmp(mode,'paint'));
        set(eraseToggle,'Value',strcmp(mode,'erase'));
    end

    function updateRadius(src)
        val = str2double(get(src,'String'));
        if ~isnan(val) && val>0
            BRUSH_RADIUS = round(val);
        else
            set(src,'String',num2str(BRUSH_RADIUS));
        end
    end

    function clearAll()
        for i = 1:numel(layers)
            layers(i).mask(:) = false;
        end
        passMask(:) = false;
        updateMinimapDisplay();
    end

    function clearPassMask()
        passMask(:) = false;
        updateMinimapDisplay();
    end

    function updateCircle()
        idx = get(mapSizePopup,'Value');
        mapSize = MAP_SIZES(idx);
        r = (mapSize / (mapSize + 32)) * (MINIMAP_SIZE/2);
        set(circleH,'XData', CENTER + r*cos(theta), ...
                    'YData', CENTER + r*sin(theta));
    end

    function updateMinimapDisplay()
        baseColor = [0.15 0.15 0.15];
        img = repmat(reshape(baseColor,1,1,3), MINIMAP_SIZE, MINIMAP_SIZE, 1);
        for i = 1:numel(layers)
            alpha = 0.4;
            if i == currentLayer && strcmp(drawMode,'layer')
                alpha = 1.0;
            end
            mask = layers(i).mask;
            col = layers(i).color;
            for c = 1:3
                chan = img(:,:,c);
                chan(mask) = (1-alpha)*chan(mask) + alpha*col(c);
                img(:,:,c) = chan;
            end
        end
        passAlpha = 0.35;
        if strcmp(drawMode,'pass')
            passAlpha = 0.75;
        end
        if any(passMask(:))
            passColor = [0.3 0.7 1.0];
            for c = 1:3
                chan = img(:,:,c);
                chan(passMask) = (1-passAlpha)*chan(passMask) + passAlpha*passColor(c);
                img(:,:,c) = chan;
            end
        end
        set(imH,'CData',img);
    end

    function startDraw(~,~)
        if ~isMouseInAxes(), return; end
        drawing = true;
        set(fig,'WindowButtonMotionFcn',@drawBrush);
        drawBrush();
    end

    function stopDraw(~,~)
        drawing = false;
        set(fig,'WindowButtonMotionFcn',[]);
    end

    function drawBrush(~,~)
        try
            if ~drawing, return; end
            cp = get(ax,'CurrentPoint');
            x = round(cp(1,1)); y = round(cp(1,2));
            if x<1 || x>MINIMAP_SIZE || y<1 || y>MINIMAP_SIZE, return; end
            dist = hypot(brushX - x, brushY - y);
            brush = dist <= BRUSH_RADIUS;

            applyBrush(brush);
            if symmetryX
                applyBrush(fliplr(brush));
            end
            if symmetryY
                applyBrush(flipud(brush));
            end
            if symmetryX && symmetryY
                applyBrush(fliplr(flipud(brush)));
            end
            updateMinimapDisplay();
        catch ME
            drawing = false;
            set(fig,'WindowButtonMotionFcn',[]);
            errordlg(['Ошибка рисования: ' ME.message], 'Ошибка');
        end
    end

    function applyBrush(brush)
        if strcmp(drawMode,'layer')
            if strcmp(paintMode,'paint')
                layers(currentLayer).mask(brush) = true;
                for i = 1:numel(layers)
                    if i ~= currentLayer
                        layers(i).mask(brush) = false;
                    end
                end
            else
                layers(currentLayer).mask(brush) = false;
            end
        else
            if strcmp(paintMode,'paint')
                passMask(brush) = true;
            else
                passMask(brush) = false;
            end
        end
    end

    function res = isMouseInAxes()
        pos = get(ax,'CurrentPoint');
        x = pos(1,1); y = pos(1,2);
        xl = get(ax,'XLim'); yl = get(ax,'YLim');
        res = (x>=xl(1) && x<=xl(2) && y>=yl(1) && y<=yl(2));
    end

    % ========== ГЕНЕРАЦИЯ TGA ==========
    function generateTGA()
        hWait = [];
        try
            idx = get(mapSizePopup,'Value');
            mapSize = MAP_SIZES(idx);
            maxH = str2double(get(maxHeightEdit,'String'));
            if isnan(maxH) || maxH<=0, maxH = MAX_HEIGHT; end

            targaSize = round(256 * (mapSize/16 + 2));
            if targaSize > 4096
                errordlg('Слишком большой размер карты. Максимум 4096 пикселей.', 'Ошибка');
                return;
            end
            if targaSize < 1
                errordlg('Размер карты слишком мал.','Ошибка'); return;
            end

            sigmaBase = str2double(get(sigmaBaseEdit,'String'));
            if isnan(sigmaBase) || sigmaBase <= 0, sigmaBase = 1; end
            kSens = str2double(get(kSensEdit,'String'));
            if isnan(kSens) || kSens < 0, kSens = 0; end
            ridgeStrength = str2double(get(ridgeStrengthEdit,'String'));
            if isnan(ridgeStrength), ridgeStrength = 1; end
            ridgeStrength = max(0, min(1, ridgeStrength));
            borderNoise = get(borderNoiseCheck,'Value');
            globalNoiseEnabled = get(globalNoiseCheck,'Value');

            hWait = waitbar(0, 'Генерация ландшафта...', 'Name', 'Генератор');

            pixelsPerCell = targaSize / mapSize;

            plainSigmaCells = 80 / 24;
            hillBaseSigmaCells = 120 / 24;
            hillDetailSigmaCells = 20 / 24;
            ridgeSigmaCells = 50 / 24;
            ridgeWarpCells = 10 / 24;
            basinSigmaCells = 70 / 24;
            volcanicSigmaCells = 30 / 24;
            desertBaseSigmaCells = 80 / 24;
            desertDirectionSigmaCells = 90 / 24;
            desertRidgeMinLenCells = 10;
            desertRidgeMaxLenCells = 16;
            desertRidgeMinWidCells = 5;
            desertRidgeMaxWidCells = 8;
            desertMinDistCells = 4;
            ridgeMinDistCells = 8;

            plainSigma = plainSigmaCells * pixelsPerCell;
            hillBaseSigma = hillBaseSigmaCells * pixelsPerCell;
            hillDetailSigma = hillDetailSigmaCells * pixelsPerCell;
            ridgeSigma = ridgeSigmaCells * pixelsPerCell;
            ridgeWarp = ridgeWarpCells * pixelsPerCell;
            basinSigma = basinSigmaCells * pixelsPerCell;
            volcanicSigma = volcanicSigmaCells * pixelsPerCell;
            desertBaseSigma = desertBaseSigmaCells * pixelsPerCell;
            desertDirectionSigma = desertDirectionSigmaCells * pixelsPerCell;
            desertRidgeMinLen = desertRidgeMinLenCells * pixelsPerCell;
            desertRidgeMaxLen = desertRidgeMaxLenCells * pixelsPerCell;
            desertRidgeMinWid = desertRidgeMinWidCells * pixelsPerCell;
            desertRidgeMaxWid = desertRidgeMaxWidCells * pixelsPerCell;
            desertMinDist = desertMinDistCells * pixelsPerCell;
            ridgeMinDist = ridgeMinDistCells * pixelsPerCell;

            desertMaxPoints = round((mapSize / 64)^2 * 60);
            ridgeMaxPoints  = round((mapSize / 64)^2 * 30);

            numLayers = numel(layers);
            heights = [layers.height];

            % ----- Извилистые границы -----
            masksForBlur = cell(numLayers,1);
            if borderNoise
                sigmaPre = 5;
                maskBlurredPre = cell(numLayers,1);
                sumWPre = zeros(MINIMAP_SIZE, MINIMAP_SIZE, 'single');
                for i = 1:numLayers
                    rawMini = single(layers(i).mask);
                    maskBlurredPre{i} = imgaussfilt(rawMini, sigmaPre);
                    sumWPre = sumWPre + maskBlurredPre{i};
                end
                sumWPre = max(sumWPre, 1e-8);
                reliefPre = zeros(MINIMAP_SIZE, MINIMAP_SIZE, 'single');
                for i = 1:numLayers
                    wi = maskBlurredPre{i} ./ sumWPre;
                    for j = i+1:numLayers
                        wj = maskBlurredPre{j} ./ sumWPre;
                        reliefPre = reliefPre + wi .* wj * abs(layers(i).height - layers(j).height);
                    end
                end
                reliefPre = reliefPre / (max(reliefPre(:)) + 1e-8);
                warpScale = 35;
                noiseX = generateFbmNoise(MINIMAP_SIZE, 10, 3, 5);
                noiseY = generateFbmNoise(MINIMAP_SIZE, 10, 3, 5);
                [X, Y] = meshgrid(single(1:MINIMAP_SIZE), single(1:MINIMAP_SIZE));
                for i = 1:numLayers
                    dx = noiseX .* reliefPre * warpScale;
                    dy = noiseY .* reliefPre * warpScale;
                    Xw = max(1, min(MINIMAP_SIZE, X + dx));
                    Yw = max(1, min(MINIMAP_SIZE, Y + dy));
                    warped = interp2(X, Y, single(layers(i).mask), Xw, Yw, 'linear', 0);
                    masksForBlur{i} = warped > 0.5;
                end
            else
                for i = 1:numLayers
                    masksForBlur{i} = single(layers(i).mask);
                end
            end

            % ----- Соседи и сигмы -----
            neighborMaxDiff = zeros(1, numLayers);
            for i = 1:numLayers
                blurI = imgaussfilt(single(masksForBlur{i}), 5);
                maxDiff = 0;
                for j = 1:numLayers
                    if i == j, continue; end
                    blurJ = imgaussfilt(single(masksForBlur{j}), 5);
                    if any(blurI(:) > 0.1 & blurJ(:) > 0.1)
                        diffH = abs(heights(i) - heights(j));
                        if diffH > maxDiff
                            maxDiff = diffH;
                        end
                    end
                end
                neighborMaxDiff(i) = maxDiff;
            end

            sigmaLayers = zeros(1, numLayers);
            for i = 1:numLayers
                if layers(i).autoSigma
                    sigmaLayers(i) = sigmaBase + kSens * (neighborMaxDiff(i)^1.5) * 100;
                else
                    sigmaLayers(i) = layers(i).sigma;
                end
            end

            % Размытие масок
            waitbar(0.1, hWait, 'Размытие масок...');
            maskBlurred = cell(numLayers,1);
            sumW = zeros(targaSize, targaSize, 'single');
            for i = 1:numLayers
                raw = single(masksForBlur{i});
                rawBig = imresize(raw, [targaSize, targaSize], 'bilinear');
                maskBlurred{i} = imgaussfilt(rawBig, sigmaLayers(i));
                sumW = sumW + maskBlurred{i};
            end
            sumW = max(sumW, 1e-8);

            baseHeight = zeros(targaSize, targaSize, 'single');
            for i = 1:numLayers
                baseHeight = baseHeight + maskBlurred{i} * single(layers(i).height);
            end
            baseHeight = baseHeight ./ sumW;

            % Маска суперплоскости
            superflatMask = zeros(targaSize, targaSize, 'single');
            for i = 1:numLayers
                if strcmp(layers(i).style, 'superflat')
                    superflatMask = superflatMask + maskBlurred{i} ./ sumW;
                end
            end
            superflatMask = min(superflatMask, 1);

            % Глобальный базовый ландшафт (привязка к клеткам)
            if globalNoiseEnabled
                globalSigmaCells = 12;   % длина волны в игровых клетках
                globalSigma = globalSigmaCells * pixelsPerCell;
                globalNoise = generateFbmNoise(targaSize, globalSigma, 3, 5) * single(0.1);
                baseHeight = baseHeight + globalNoise;
                baseHeight = max(0, min(1, baseHeight));
            end

            % Веса стилей
            waitbar(0.3, hWait, 'Веса стилей...');
            plainWeight    = zeros(targaSize, targaSize, 'single');
            hillWeight     = zeros(targaSize, targaSize, 'single');
            mountWeight    = zeros(targaSize, targaSize, 'single');
            basinWeight    = zeros(targaSize, targaSize, 'single');
            volcanicWeight = zeros(targaSize, targaSize, 'single');
            desertWeight   = zeros(targaSize, targaSize, 'single');
            desertRidgeWeight = zeros(targaSize, targaSize, 'single');
            superflatWeight = zeros(targaSize, targaSize, 'single');
            for i = 1:numLayers
                w = maskBlurred{i} ./ sumW;
                switch layers(i).style
                    case 'plain',        plainWeight        = plainWeight + w;
                    case 'hill',         hillWeight         = hillWeight + w;
                    case 'mountain',     mountWeight        = mountWeight + w;
                    case 'basin',        basinWeight        = basinWeight + w;
                    case 'volcanic',     volcanicWeight     = volcanicWeight + w;
                    case 'desert',       desertWeight       = desertWeight + w;
                    case 'desert_ridge', desertRidgeWeight  = desertRidgeWeight + w;
                    case 'superflat',    superflatWeight    = superflatWeight + w;
                end
            end

            % Шум стилей
            waitbar(0.4, hWait, 'Шум стилей...');

            plainNoise = generateFbmNoise(targaSize, plainSigma, 3, 5) * single(0.50);
            hillNoise = generateFbmNoise(targaSize, hillBaseSigma, 3, 5) * single(2.80) ...
                      + generateFbmNoise(targaSize, hillDetailSigma, 2, 4) * single(0.05);
            mountainNoise = zeros(targaSize, targaSize, 'single');
            for d = 1:5
                angle = rand() * pi;
                mountainNoise = mountainNoise + generateDirectionalRidgeNoise(targaSize, ...
                    ridgeSigma, ridgeWarp, 4, angle);
            end
            mountainNoise = mountainNoise / (max(abs(mountainNoise(:)))+1e-8) * single(0.12);
            basinNoise = -generateFbmNoise(targaSize, basinSigma, 3, 5) * single(0.12);
            volcanicNoise = generateFbmNoise(targaSize, volcanicSigma, 3, 5) * single(0.02);

            desertAngle = 0;
            ridgeAngle = 0;
            for i = 1:numLayers
                if strcmp(layers(i).style, 'desert') && desertAngle == 0
                    desertAngle = layers(i).ridgeAngle;
                end
                if strcmp(layers(i).style, 'desert_ridge') && ridgeAngle == 0
                    ridgeAngle = layers(i).ridgeAngle;
                end
            end

            desertNoise = generateDesertRidgeNoise(targaSize, ...
                desertMinDist, desertMaxPoints, ...
                desertRidgeMinLen, desertRidgeMaxLen, ...
                desertRidgeMinWid, desertRidgeMaxWid, ...
                single(0.06), desertAngle, 5);
            desertRidgeNoise = generateDesertRidgeNoise(targaSize, ...
                ridgeMinDist, ridgeMaxPoints, ...
                desertRidgeMinLen, desertRidgeMaxLen, ...
                desertRidgeMinWid, desertRidgeMaxWid, ...
                single(0.30), ridgeAngle, 3);

            styleNoise = plainNoise .* plainWeight ...
                       + hillNoise  .* hillWeight ...
                       + mountainNoise .* mountWeight ...
                       + basinNoise .* basinWeight ...
                       + volcanicNoise .* volcanicWeight ...
                       + desertNoise .* desertWeight ...
                       + desertRidgeNoise .* desertRidgeWeight;
            % Подавляем стилевой шум в суперплоскости
            styleNoise = styleNoise .* (1 - superflatMask);

            % Маска прохода
            waitbar(0.5, hWait, 'Маска прохода...');
            passRaw = single(passMask);
            passBig = imresize(passRaw, [targaSize, targaSize], 'bilinear');
            passBlurred = imgaussfilt(passBig, sigmaBase);
            passBlurred = min(passBlurred, 1);

            relief = zeros(targaSize, targaSize, 'single');
            for i = 1:numLayers
                wi = maskBlurred{i} ./ sumW;
                for j = i+1:numLayers
                    wj = maskBlurred{j} ./ sumW;
                    relief = relief + wi .* wj * abs(layers(i).height - layers(j).height);
                end
            end
            relief = relief / (max(relief(:)) + 1e-8);

            waitbar(0.6, hWait, 'Склоновый шум...');
            [gx, gy] = gradient(baseHeight);
            slope = sqrt(gx.^2 + gy.^2);
            slope = slope / (max(slope(:)) + 1e-8);

            slopeRidge = zeros(targaSize, targaSize, 'single');
            for d = 1:4
                angle = rand() * pi;
                slopeRidge = slopeRidge + generateDirectionalRidgeNoise(targaSize, ...
                    ridgeSigma*0.8, ridgeWarp*0.8, 3, angle);
            end
            slopeRidge = slopeRidge / (max(abs(slopeRidge(:)))+1e-8);

            slopeSuppression = 1 - 0.2 * (slope.^2);
            slopeNoise = slopeRidge .* slope * single(0.32) .* single(ridgeStrength) .* relief .* slopeSuppression;
            slopeNoise = slopeNoise .* (1 - passBlurred);
            slopeNoise = slopeNoise .* (1 - superflatMask);

            % Сборка
            waitbar(0.8, hWait, 'Сборка...');
            finalHeight = baseHeight + styleNoise + slopeNoise;
            finalHeight = max(0, min(1, finalHeight));
            finalHeight = imgaussfilt(finalHeight, 0.4);

            waitbar(0.95, hWait, 'Сохранение...');
            gray = uint8(finalHeight * 255);
            rgba = cat(3, gray, gray, gray, 255*ones(size(gray),'uint8'));

            waitbar(1, hWait, 'Готово');
            pause(0.2);
            close(hWait);
            hWait = [];

            [file, path] = uiputfile('*.tga','Сохранить Targa-файл');
            if isequal(file,0), return; end
            write_tga32(fullfile(path, file), rgba);
            msgbox(sprintf('Targa сохранён.\nРазмер: %dx%d\nИгровой размер: %d\nMax Height: %d',...
                   targaSize, targaSize, mapSize, maxH), 'Успех');
        catch ME
            if ~isempty(hWait) && ishandle(hWait)
                close(hWait);
            end
            errordlg(['Ошибка генерации: ' ME.message], 'Ошибка');
        end
    end

    % ========== генераторы шума (single) ==========
    function noise = generateDirectionalRidgeNoise(sz, sigma0, warpAmp, octaves, angle)
        noise = zeros(sz, sz, 'single');
        for oct = 1:octaves
            raw = randn(sz, sz, 'single');
            sigma = sigma0 / oct;
            [dx, dy] = meshgrid(-2*ceil(sigma):2*ceil(sigma), -2*ceil(sigma):2*ceil(sigma));
            xr = dx*cos(angle) - dy*sin(angle);
            yr = dx*sin(angle) + dy*cos(angle);
            kernel = exp(-(xr.^2)/(2*(sigma*2)^2) - (yr.^2)/(2*sigma^2));
            kernel = kernel / sum(kernel(:));
            filtered = conv2(raw, kernel, 'same');
            noise = noise + filtered * (0.5^(oct-1));
        end
        if warpAmp > 0
            dx = imgaussfilt(randn(sz,sz,'single'), sigma0/2) * warpAmp;
            dy = imgaussfilt(randn(sz,sz,'single'), sigma0/2) * warpAmp;
            [X, Y] = meshgrid(single(1:sz), single(1:sz));
            Xw = X + dx; Yw = Y + dy;
            noise = interp2(X, Y, noise, Xw, Yw, 'cubic', 0);
        end
        noise = abs(noise);
    end

    function noise = generateDirectionalSineNoise(sz, sigma0, warpAmp, octaves, angle)
        noise = zeros(sz, sz, 'single');
        for oct = 1:octaves
            raw = randn(sz, sz, 'single');
            sigma = sigma0 / oct;
            [dx, dy] = meshgrid(-2*ceil(sigma):2*ceil(sigma), -2*ceil(sigma):2*ceil(sigma));
            xr = dx*cos(angle) - dy*sin(angle);
            yr = dx*sin(angle) + dy*cos(angle);
            kernel = exp(-(xr.^2)/(2*(sigma*2)^2) - (yr.^2)/(2*sigma^2));
            kernel = kernel / sum(kernel(:));
            filtered = conv2(raw, kernel, 'same');
            noise = noise + filtered * (0.5^(oct-1));
        end
        if warpAmp > 0
            dx = imgaussfilt(randn(sz,sz,'single'), sigma0/2) * warpAmp;
            dy = imgaussfilt(randn(sz,sz,'single'), sigma0/2) * warpAmp;
            [X, Y] = meshgrid(single(1:sz), single(1:sz));
            Xw = X + dx; Yw = Y + dy;
            noise = interp2(X, Y, noise, Xw, Yw, 'cubic', 0);
        end
    end

    function noise = generateFbmNoise(sz, sigma0, octaves, warpAmp)
        noise = zeros(sz, sz, 'single');
        for oct = 1:octaves
            raw = randn(sz, sz, 'single');
            sigma = sigma0 / oct;
            filtered = imgaussfilt(raw, sigma);
            noise = noise + filtered * (0.5^(oct-1));
        end
        if warpAmp > 0
            dx = imgaussfilt(randn(sz,sz,'single'), sigma0/2) * warpAmp;
            dy = imgaussfilt(randn(sz,sz,'single'), sigma0/2) * warpAmp;
            [X, Y] = meshgrid(single(1:sz), single(1:sz));
            Xw = X + dx; Yw = Y + dy;
            noise = interp2(X, Y, noise, Xw, Yw, 'cubic', 0);
        end
        noise = noise / (max(abs(noise(:))) + 1e-8);
    end

    function noise = generateDesertRidgeNoise(sz, minDist, maxPoints, minLength, maxLength, minWidth, maxWidth, amplitude, baseAngleDeg, angleDeviationDeg)
        points = poissonDisk(sz, minDist);
        nPoints = size(points, 1);
        if nPoints > maxPoints
            idx = randperm(nPoints, maxPoints);
            points = points(idx, :);
            nPoints = maxPoints;
        end

        noise = zeros(sz, sz, 'single');
        [X, Y] = meshgrid(single(1:sz), single(1:sz));

        modulationAmplitude = amplitude * single(0.35);

        for k = 1:nPoints
            cx = single(points(k,1));
            cy = single(points(k,2));

            L = single(minLength + rand() * (maxLength - minLength));
            W = single(minWidth  + rand() * (maxWidth  - minWidth));

            angleDev = (rand()*2 - 1) * angleDeviationDeg;
            ang = baseAngleDeg + angleDev;
            angleRad = single(ang * pi / 180);
            cosA = cos(angleRad);
            sinA = sin(angleRad);

            lambda = L * single(0.6 + 0.4 * rand());
            A_sin  = W * single(0.01 + 0.05 * rand());
            lambda_mod = L * single(0.8 + 0.4 * rand());
            phase = single(rand() * 2 * pi);

            dx = X - cx;
            dy = Y - cy;
            u = dx * cosA + dy * sinA;
            v_perp = dx * (-sinA) + dy * cosA;

            v_center = A_sin * sin(2 * pi * u / lambda);
            v_curved = v_perp - v_center;

            sigma_gentle = W * single(0.4);
            sigma_steep  = W * single(0.3);
            widthProfile = zeros(size(v_curved), 'single');
            pos = v_curved >= 0;
            neg = v_curved < 0;
            widthProfile(pos) = exp(-v_curved(pos) / sigma_gentle);
            widthProfile(neg) = exp(v_curved(neg) / sigma_steep);

            baseAmp = amplitude * single(0.8 + 0.4 * rand());
            heightMap = baseAmp + modulationAmplitude * cos(2 * pi * u / lambda_mod + phase);
            lengthProfile = exp(- (u.^2) / (2 * (L/2)^2));

            ridge = heightMap .* widthProfile .* lengthProfile;
            noise = noise + ridge;
        end

        noise = amplitude * tanh(noise / amplitude);
    end

    function pts = poissonDisk(sz, r)
        cellSize = r / sqrt(2);
        cols = ceil(sz / cellSize) + 1;
        rows = ceil(sz / cellSize) + 1;
        grid = -ones(rows, cols);
        pts = zeros(0,2);
        active = [];

        p = [rand()*sz, rand()*sz];
        pts = [pts; p];
        active = [active; 1];
        col = floor(p(1)/cellSize) + 1;
        row = floor(p(2)/cellSize) + 1;
        grid(row, col) = 1;

        maxAttempts = 30;
        while ~isempty(active)
            idx = randi(length(active));
            activeIdx = active(idx);
            p = pts(activeIdx, :);
            found = false;
            for attempt = 1:maxAttempts
                angle = 2*pi*rand();
                radius = r * (1 + rand());
                newX = p(1) + radius*cos(angle);
                newY = p(2) + radius*sin(angle);
                if newX < 0 || newX >= sz || newY < 0 || newY >= sz
                    continue;
                end
                col = floor(newX/cellSize) + 1;
                row = floor(newY/cellSize) + 1;
                ok = true;
                for i = max(1,row-2):min(rows,row+2)
                    for j = max(1,col-2):min(cols,col+2)
                        if grid(i,j) ~= -1
                            p2 = pts(grid(i,j), :);
                            if sqrt((newX-p2(1))^2 + (newY-p2(2))^2) < r
                                ok = false;
                                break;
                            end
                        end
                    end
                    if ~ok, break; end
                end
                if ok
                    pts = [pts; [newX, newY]];
                    active = [active; size(pts,1)];
                    grid(row, col) = size(pts,1);
                    found = true;
                    break;
                end
            end
            if ~found
                active(idx) = [];
            end
        end
    end

    function closeFig(~,~)
        delete(fig);
    end
end

% ========== Запись TGA (быстрая, векторизованная) ==========
function write_tga32(filename, rgba)
    [height, width, ~] = size(rgba);
    header = zeros(1,18,'uint8');
    header(2) = 0;
    header(3) = 2;
    wb = typecast(uint16(width),'uint8');
    hb = typecast(uint16(height),'uint8');
    header(13) = wb(1); header(14) = wb(2);
    header(15) = hb(1); header(16) = hb(2);
    header(17) = 32;
    header(18) = 8;

    bgr = rgba(end:-1:1, :, [3 2 1 4]);
    data = permute(bgr, [3 2 1]);
    data = data(:);

    fid = fopen(filename, 'w', 'l');
    if fid == -1, error('Cannot create file %s', filename); end
    fwrite(fid, header, 'uint8');
    fwrite(fid, data, 'uint8');
    fclose(fid);
end
