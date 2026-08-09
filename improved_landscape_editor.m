function terrain_editor_gui()
    % TERRAIN_EDITOR_GUI  Редактор ландшафта на основе слоёв
    %   - Попарное размытие масок: σ = σ_base + kSens * (|ΔH|^1.5) * 100
    %   - Отдельная маска «Проход» для подавления гор на перепадах.
    %   - Извилистые границы (искажение масок до размытия).
    %   - Стили: Горы, Холмы, Равнина, Низина, Вулканическая равнина.

    MINIMAP_SIZE  = 256;
    MAP_SIZES     = [16,32,48,64,80,96,112,128];
    BASE_MAP_SIZE = 64;
    MAX_HEIGHT    = 8000;
    BRUSH_RADIUS  = 8;

    styles = {...
        'Горы',                  'mountain', [0.7 0.5 0.1];
        'Холмы',                 'hill',     [0.9 0.8 0.3];
        'Равнина',               'plain',    [0.5 0.8 0.3];
        'Низина',                'basin',    [0.2 0.2 0.6];
        'Вулканическая равнина', 'volcanic', [0.3 0.3 0.3];
        };
    styleNames   = styles(:,1);
    styleIds     = styles(:,2);
    styleColors  = cat(1, styles{:,3});

    layers = struct('mask', {}, 'height', {}, 'style', {}, 'name', {}, 'color', {}, ...
                    'autoSigma', {}, 'sigma', {});
    defaultLayer = struct(...
        'mask', false(MINIMAP_SIZE, MINIMAP_SIZE), ...
        'height', 0.5, ...
        'style', 'plain', ...
        'name', 'Равнина', ...
        'color', styleColors(3,:), ...
        'autoSigma', true, ...
        'sigma', 1);
    layers(end+1) = defaultLayer;
    currentLayer = 1;

    passMask = false(MINIMAP_SIZE, MINIMAP_SIZE);
    drawMode = 'layer';
    paintMode = 'paint';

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

    uicontrol('Parent',toolPanel,'Style','pushbutton',...
        'String','Сгенерировать TGA',...
        'Position',[200, yPos-475, 150,30],...
        'BackgroundColor',[0.7,1,0.7],...
        'Callback',@(~,~) generateTGA());
    uicontrol('Parent',toolPanel,'Style','pushbutton',...
        'String','Очистить всё',...
        'Position',[200, yPos-515, 70,30],...
        'BackgroundColor',[1,0.8,0.8],...
        'Callback',@(~,~) clearAll());
    uicontrol('Parent',toolPanel,'Style','pushbutton',...
        'String','Очистить проход',...
        'Position',[280, yPos-515, 100,30],...
        'BackgroundColor',[0.8,0.9,1],...
        'Callback',@(~,~) clearPassMask());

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
            'sigma', str2double(get(sigmaBaseEdit,'String')));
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
        if ~drawing, return; end
        cp = get(ax,'CurrentPoint');
        x = round(cp(1,1)); y = round(cp(1,2));
        if x<1 || x>MINIMAP_SIZE || y<1 || y>MINIMAP_SIZE, return; end
        [xx,yy] = meshgrid(1:MINIMAP_SIZE,1:MINIMAP_SIZE);
        dist = sqrt((xx-x).^2 + (yy-y).^2);
        brush = dist <= BRUSH_RADIUS;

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
        updateMinimapDisplay();
    end

    function res = isMouseInAxes()
        pos = get(ax,'CurrentPoint');
        x = pos(1,1); y = pos(1,2);
        xl = get(ax,'XLim'); yl = get(ax,'YLim');
        res = (x>=xl(1) && x<=xl(2) && y>=yl(1) && y<=yl(2));
    end

    % ========== ГЕНЕРАЦИЯ TGA (попарное размытие) ==========
    function generateTGA()
        idx = get(mapSizePopup,'Value');
        mapSize = MAP_SIZES(idx);
        maxH = str2double(get(maxHeightEdit,'String'));
        if isnan(maxH) || maxH<=0, maxH = MAX_HEIGHT; end
    
        targaSize = round(256 * (mapSize/16 + 2));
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
    
        hWait = waitbar(0, 'Генерация ландшафта...', 'Name', 'Генератор');
    
        numLayers = numel(layers);
        heights = [layers.height];
    
        % ----- Извилистые границы (если включены) -----
        masksForBlur = cell(numLayers,1);
        if borderNoise
            sigmaPre = 5;
            maskBlurredPre = cell(numLayers,1);
            sumWPre = zeros(MINIMAP_SIZE, MINIMAP_SIZE);
            for i = 1:numLayers
                rawMini = double(layers(i).mask);
                maskBlurredPre{i} = imgaussfilt(rawMini, sigmaPre);
                sumWPre = sumWPre + maskBlurredPre{i};
            end
            sumWPre = max(sumWPre, 1e-8);
            reliefPre = zeros(MINIMAP_SIZE, MINIMAP_SIZE);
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
            [X, Y] = meshgrid(1:MINIMAP_SIZE, 1:MINIMAP_SIZE);
            for i = 1:numLayers
                dx = noiseX .* reliefPre * warpScale;
                dy = noiseY .* reliefPre * warpScale;
                Xw = max(1, min(MINIMAP_SIZE, X + dx));
                Yw = max(1, min(MINIMAP_SIZE, Y + dy));
                warped = interp2(X, Y, double(layers(i).mask), Xw, Yw, 'linear', 0);
                masksForBlur{i} = warped > 0.5;
            end
        else
            for i = 1:numLayers
                masksForBlur{i} = layers(i).mask;
            end
        end
    
        % ----- Определение соседей для каждого слоя -----
        neighborMaxDiff = zeros(1, numLayers);
        for i = 1:numLayers
            % Размываем маску слоя i с небольшой сигмой для поиска соседей
            blurI = imgaussfilt(double(masksForBlur{i}), 5);
            maxDiff = 0;
            for j = 1:numLayers
                if i == j, continue; end
                blurJ = imgaussfilt(double(masksForBlur{j}), 5);
                % Проверяем, есть ли пересечение (область, где обе маски > 0.1)
                if any(blurI(:) > 0.1 & blurJ(:) > 0.1)
                    diffH = abs(heights(i) - heights(j));
                    if diffH > maxDiff
                        maxDiff = diffH;
                    end
                end
            end
            neighborMaxDiff(i) = maxDiff;
        end
    
        % ----- Сигмы для слоёв (по соседям) -----
        sigmaLayers = zeros(1, numLayers);
        for i = 1:numLayers
            if layers(i).autoSigma
                sigmaLayers(i) = sigmaBase + kSens * (neighborMaxDiff(i)^1.5) * 100;
            else
                sigmaLayers(i) = layers(i).sigma;
            end
        end
    
        % Размытие масок (каждая со своей сигмой)
        waitbar(0.1, hWait, 'Размытие масок...');
        maskBlurred = cell(numLayers,1);
        sumW = zeros(targaSize, targaSize);
        for i = 1:numLayers
            raw = double(masksForBlur{i});
            rawBig = imresize(raw, [targaSize, targaSize], 'bilinear');
            maskBlurred{i} = imgaussfilt(rawBig, sigmaLayers(i));
            sumW = sumW + maskBlurred{i};
        end
        sumW = max(sumW, 1e-8);
    
        baseHeight = zeros(targaSize, targaSize);
        for i = 1:numLayers
            baseHeight = baseHeight + maskBlurred{i} * layers(i).height;
        end
        baseHeight = baseHeight ./ sumW;
    
        % Веса стилей
        waitbar(0.3, hWait, 'Веса стилей...');
        plainWeight   = zeros(targaSize, targaSize);
        hillWeight    = zeros(targaSize, targaSize);
        mountWeight   = zeros(targaSize, targaSize);
        basinWeight   = zeros(targaSize, targaSize);
        volcanicWeight = zeros(targaSize, targaSize);
        for i = 1:numLayers
            w = maskBlurred{i} ./ sumW;
            switch layers(i).style
                case 'plain',    plainWeight    = plainWeight + w;
                case 'hill',     hillWeight     = hillWeight + w;
                case 'mountain', mountWeight    = mountWeight + w;
                case 'basin',    basinWeight    = basinWeight + w;
                case 'volcanic', volcanicWeight = volcanicWeight + w;
            end
        end
    
        % Шум стилей
        waitbar(0.4, hWait, 'Шум стилей...');
        plainNoise = generateFbmNoise(targaSize, 45, 4, 5) * 0.005;
        hillNoise = generateFbmNoise(targaSize, 25, 4, 8) * 0.06;
        ridgeSigma0 = 50 * (mapSize / BASE_MAP_SIZE);
        ridgeWarp   = 10 * (mapSize / BASE_MAP_SIZE);
        mountainNoise = zeros(targaSize, targaSize);
        for d = 1:5
            angle = rand() * pi;
            mountainNoise = mountainNoise + generateDirectionalRidgeNoise(targaSize, ...
                ridgeSigma0, ridgeWarp, 4, angle);
        end
        mountainNoise = mountainNoise / (max(abs(mountainNoise(:)))+1e-8) * 0.12;
        basinNoise = -generateFbmNoise(targaSize, 35, 3, 6) * 0.04;
        volcanicNoise = generateFbmNoise(targaSize, 30, 3, 5) * 0.02;
    
        styleNoise = plainNoise .* plainWeight ...
                   + hillNoise  .* hillWeight ...
                   + mountainNoise .* mountWeight ...
                   + basinNoise .* basinWeight ...
                   + volcanicNoise .* volcanicWeight;
    
        % Маска прохода
        waitbar(0.5, hWait, 'Маска прохода...');
        passRaw = double(passMask);
        passBig = imresize(passRaw, [targaSize, targaSize], 'bilinear');
        passBlurred = imgaussfilt(passBig, sigmaBase);
        passBlurred = min(passBlurred, 1);
    
        % Карта рельефа для склонового шума
        relief = zeros(targaSize, targaSize);
        for i = 1:numLayers
            wi = maskBlurred{i} ./ sumW;
            for j = i+1:numLayers
                wj = maskBlurred{j} ./ sumW;
                relief = relief + wi .* wj * abs(layers(i).height - layers(j).height);
            end
        end
        relief = relief / (max(relief(:)) + 1e-8);
    
        % Склоновый шум
        waitbar(0.6, hWait, 'Склоновый шум...');
        [gx, gy] = gradient(baseHeight);
        slope = sqrt(gx.^2 + gy.^2);
        slope = slope / (max(slope(:)) + 1e-8);
    
        slopeRidge = zeros(targaSize, targaSize);
        for d = 1:4
            angle = rand() * pi;
            slopeRidge = slopeRidge + generateDirectionalRidgeNoise(targaSize, ...
                ridgeSigma0*0.8, ridgeWarp*0.8, 3, angle);
        end
        slopeRidge = slopeRidge / (max(abs(slopeRidge(:)))+1e-8);
    
        slopeSuppression = 1 - 0.2 * (slope.^2);
        slopeNoise = slopeRidge .* slope * 0.32 .* ridgeStrength .* relief .* slopeSuppression;
        slopeNoise = slopeNoise .* (1 - passBlurred);
    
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
    
        [file, path] = uiputfile('*.tga','Сохранить Targa-файл');
        if isequal(file,0), return; end
        write_tga32(fullfile(path, file), rgba);
        msgbox(sprintf('Targa сохранён.\nРазмер: %dx%d\nИгровой размер: %d\nMax Height: %d',...
               targaSize, targaSize, mapSize, maxH), 'Успех');
    end

    function noise = generateDirectionalRidgeNoise(sz, sigma0, warpAmp, octaves, angle)
        noise = zeros(sz, sz);
        for oct = 1:octaves
            raw = randn(sz, sz);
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
            dx = imgaussfilt(randn(sz,sz), sigma0/2) * warpAmp;
            dy = imgaussfilt(randn(sz,sz), sigma0/2) * warpAmp;
            [X, Y] = meshgrid(1:sz, 1:sz);
            Xw = X + dx; Yw = Y + dy;
            noise = interp2(X, Y, noise, Xw, Yw, 'cubic', 0);
        end
        noise = abs(noise);
    end

    function noise = generateFbmNoise(sz, sigma0, octaves, warpAmp)
        noise = zeros(sz, sz);
        for oct = 1:octaves
            raw = randn(sz, sz);
            sigma = sigma0 / oct;
            filtered = imgaussfilt(raw, sigma);
            noise = noise + filtered * (0.5^(oct-1));
        end
        if warpAmp > 0
            dx = imgaussfilt(randn(sz,sz), sigma0/2) * warpAmp;
            dy = imgaussfilt(randn(sz,sz), sigma0/2) * warpAmp;
            [X, Y] = meshgrid(1:sz, 1:sz);
            Xw = X + dx; Yw = Y + dy;
            noise = interp2(X, Y, noise, Xw, Yw, 'cubic', 0);
        end
        noise = noise / (max(abs(noise(:))) + 1e-8);
    end

    function closeFig(~,~)
        delete(fig);
    end
end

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

    data = zeros(width*height*4, 1, 'uint8');
    idx = 1;
    for y = height:-1:1
        for x = 1:width
            data(idx)   = rgba(y,x,3);
            data(idx+1) = rgba(y,x,2);
            data(idx+2) = rgba(y,x,1);
            data(idx+3) = rgba(y,x,4);
            idx = idx + 4;
        end
    end
    fid = fopen(filename, 'w', 'l');
    if fid == -1, error('Cannot create file %s', filename); end
    fwrite(fid, header, 'uint8');
    fwrite(fid, data, 'uint8');
    fclose(fid);
end